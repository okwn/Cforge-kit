# Secure File I/O Rules for C

Rules and patterns for secure file operations.

## Core Rules

1. **Never trust user-provided paths**
2. **Always validate file operations**
3. **Use safe path handling**

## Good Patterns

### 1. Path Validation

```c
// GOOD: Canonicalize and validate path
#include <stdlib.h>
#include <string.h>

#define MAX_PATH_LEN 4096

bool is_safe_path(const char* user_path) {
    char resolved[MAX_PATH_LEN];
    char* result = realpath(user_path, resolved);

    if (result == NULL) {
        return false;  // Path doesn't exist or is too long
    }

    // Check against allowed directory
    const char* allowed_dir = "/safe/directory";
    size_t allowed_len = strlen(allowed_dir);

    if (strncmp(resolved, allowed_dir, allowed_len) != 0) {
        return false;  // Path escapes allowed directory
    }

    return true;
}
```

### 2. Safe File Opening

```c
// GOOD: Safe file open with mode validation
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

typedef enum {
    FILE_MODE_READ,
    FILE_MODE_WRITE,
    FILE_MODE_APPEND,
} FileMode;

errno_t safe_fopen(FILE** out_file, const char* path, FileMode mode) {
    if (out_file == NULL || path == NULL) {
        return EINVAL;
    }
    *out_file = NULL;

    if (!is_safe_path(path)) {
        return EACCES;  // Path traversal attempt
    }

    const char* mode_str;
    switch (mode) {
        case FILE_MODE_READ:    mode_str = "r"; break;
        case FILE_MODE_WRITE:    mode_str = "w"; break;
        case FILE_MODE_APPEND:  mode_str = "a"; break;
        default:                 return EINVAL;
    }

    FILE* f = fopen(path, mode_str);
    if (f == NULL) {
        return errno;
    }

    *out_file = f;
    return 0;
}

// Usage
FILE* f;
errno_t err = safe_fopen(&f, user_path, FILE_MODE_READ);
if (err != 0) {
    // handle error
}
```

### 3. Safe Temporary Files

```c
// GOOD: Secure temporary file creation
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

errno_t safe_create_temp(const char* dir, FILE** out_file) {
    if (out_file == NULL) {
        return EINVAL;
    }
    *out_file = NULL;

    char template[256];
    snprintf(template, sizeof(template), "%s/myapp.XXXXXX", dir);

    int fd = mkstemp(template);
    if (fd == -1) {
        return errno;
    }

    FILE* f = fdopen(fd, "w+");
    if (f == NULL) {
        close(fd);
        return errno;
    }

    // Remove from filesystem - keep open until closed
    unlink(template);

    *out_file = f;
    return 0;
}
```

### 4. Bounded File Read

```c
// GOOD: Read with bounds checking
#include <stdio.h>
#include <stddef.h>
#include <string.h>

errno_t safe_read_file(const char* path, uint8_t* buffer,
                       size_t buf_size, size_t* out_read) {
    if (buffer == NULL || buf_size == 0) {
        return EINVAL;
    }

    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        return errno;
    }

    // Get file size
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (file_size < 0 || (size_t)file_size > buf_size) {
        fclose(f);
        return ERANGE;  // File too large
    }

    size_t read = fread(buffer, 1, file_size, f);
    fclose(f);

    *out_read = read;
    return 0;
}
```

## Bad Patterns

### Path Traversal

```c
// BAD: Path traversal vulnerability
void unsafe_file_open(const char* user_path) {
    char path[256];
    snprintf(path, sizeof(path), "/var/data/%s", user_path);
    FILE* f = fopen(path, "r");  // Could be /var/data/../../../etc/passwd
}

// GOOD: Validate before use
void safe_file_open(const char* user_path) {
    char path[256];
    if (snprintf(path, sizeof(path), "/var/data/%s", user_path) >= sizeof(path)) {
        return;  // Path too long
    }

    if (!is_safe_path(path)) {
        return;  // Path traversal detected
    }

    FILE* f = fopen(path, "r");
}
```

### Race Conditions (TOCTOU)

```c
// BAD: Time-of-check to time-of-use (TOCTOU)
bool unsafe_check_and_open(const char* path) {
    if (access(path, R_OK) != 0) {  // Check
        return false;
    }
    // Race window: file could be replaced here!
    FILE* f = fopen(path, "r");     // Use
    if (f == NULL) {
        return false;
    }
    fclose(f);
    return true;
}

// GOOD: Open directly and check result
bool safe_open(const char* path) {
    FILE* f = fopen(path, "r");  // Try to open directly
    if (f == NULL) {
        return false;
    }
    fclose(f);
    return true;
}
```

### Unsafe temp file

```c
// BAD: Predictable temp file
FILE* bad_temp() {
    return fopen("/tmp/tempfile.txt", "w");  // Predictable name!
}

// GOOD: Unique temp file
FILE* good_temp() {
    char template[] = "/tmp/myapp.XXXXXX";
    int fd = mkstemp(template);
    if (fd == -1) return NULL;
    return fdopen(fd, "w");
}
```

## File Descriptor Safety

```c
// GOOD: Clean up file descriptors
#include <stdlib.h>

typedef struct {
    int fd;
    FILE* file;
} AutoFile;

AutoFile* auto_file_open(const char* path, const char* mode) {
    AutoFile* af = malloc(sizeof(AutoFile));
    if (af == NULL) return NULL;

    af->fd = -1;
    af->file = fopen(path, mode);
    if (af->file == NULL) {
        free(af);
        return NULL;
    }

    af->fd = fileno(af->file);
    return af;
}

void auto_file_close(AutoFile* af) {
    if (af == NULL) return;
    if (af->file) fclose(af->file);
    if (af->fd >= 0) close(af->fd);
    free(af);
}
```

## Environment Variables

```c
// GOOD: Never use environment variables for file paths
const char* get_config_path() {
    // BAD: return getenv("CONFIG_PATH");  // Can be manipulated!

    // GOOD: Use compile-time constant or secure config
    return "/etc/myapp/config.json";
}
```

## Static Analysis

### Clang-Tidy

```bash
clang-tidy -checks='cppcoreguidelines-*,bugprone-*,misc-*' src/*.c
```

Detects:
- Path construction issues
- Missing fclose
- Unsafe temporary files

### Cppcheck

```bash
cppcheck --enable=all --std=c17 src/
```

## Audit Checklist

- [ ] All file paths validated before use
- [ ] Path traversal protections in place
- [ ] No predictable temporary files
- [ ] File descriptors closed on all paths
- [ ] No sensitive data in filenames
- [ ] Appropriate file permissions set