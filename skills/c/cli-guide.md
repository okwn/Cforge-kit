# CLI Guide — CLI Application Patterns in C

## Purpose

This file defines patterns for command-line interface applications in C. It covers argument parsing, exit codes, environment variables, configuration files, output formatting, and signal handling. Agents must follow these conventions when creating CLI applications in C.

## Argument Parsing

### Rule: Use `getopt_long()` for POSIX-compatible argument parsing

```c
/**
 * @file cli_parser.h
 * @brief Argument parsing for CLI applications.
 *
 * Use getopt_long() for POSIX-compatible parsing.
 * Document the option semantics in the header.
 */

#include <getopt.h>
#include <stdbool.h>

/**
 * CLI option definitions.
 */
static const struct option long_options[] = {
    {"help",       no_argument,       NULL, 'h'},
    {"verbose",    no_argument,       NULL, 'v'},
    {"output",     required_argument, NULL, 'o'},
    {"config",     required_argument, NULL, 'c'},
    {"count",      required_argument, NULL, 'n'},
    {"quiet",      no_argument,       NULL, 'q'},
    {"version",    no_argument,       NULL, 'V'},
    {NULL, 0, NULL, 0}
};

/**
 * Short options string for getopt_long.
 * Colon after option means it requires an argument.
 */
#define CLI_OPTIONS "hvo:c:n:qV"

/**
 * Usage information.
 */
static void print_usage(const char* program_name) {
    fprintf(stderr,
        "Usage: %s [OPTIONS] INPUT_FILE\n"
        "\n"
        "Process INPUT_FILE according to options.\n"
        "\n"
        "Options:\n"
        "  -h, --help          Display this help and exit\n"
        "  -v, --verbose       Increase verbosity (can be repeated)\n"
        "  -o, --output=FILE   Write output to FILE (default: stdout)\n"
        "  -c, --config=FILE   Use FILE for configuration\n"
        "  -n, --count=N       Process N items (default: all)\n"
        "  -q, --quiet         Suppress non-error output\n"
        "  -V, --version       Print version and exit\n"
        "\n"
        "Examples:\n"
        "  %s input.csv -o output.txt\n"
        "  %s --config=myrules.cfg --verbose data/\n",
        program_name, program_name, program_name);
}

/**
 * Parse command line arguments into options struct.
 *
 * @param argc From main()
 * @param argv From main()
 * @param[out] opts Parsed options
 * @param[out] input_file Positional argument (if not NULL, required)
 * @return 0 on success, 2 for usage error, 1 for other error
 */
int parse_arguments(int argc, char** argv, CliOptions* opts, char** input_file) {
    if (opts == NULL) {
        return 1;
    }

    /* Set defaults */
    *opts = (CliOptions){
        .help = false,
        .version = false,
        .verbose = 0,
        .quiet = false,
        .output_file = NULL,
        .config_file = NULL,
        .count = 0,  /* 0 means "all" */
    };

    int opt;
    int option_index = 0;

    /* getopt_long returns -1 when done, '?' for unknown, ':' for missing arg */
    while ((opt = getopt_long(argc, argv, CLI_OPTIONS, long_options, &option_index)) != -1) {
        switch (opt) {
        case 'h':
            opts->help = true;
            break;

        case 'V':
            opts->version = true;
            break;

        case 'v':
            opts->verbose++;
            break;

        case 'q':
            opts->quiet = true;
            break;

        case 'o':
            opts->output_file = optarg;
            break;

        case 'c':
            opts->config_file = optarg;
            break;

        case 'n':
            opts->count = (size_t)strtoull(optarg, NULL, 10);
            break;

        case '?':
            /* getopt_long already printed an error */
            print_usage(argv[0]);
            return 2;  /* Usage error */

        case ':':
            /* Missing required argument */
            fprintf(stderr, "%s: option '%s' requires an argument\n",
                    argv[0], argv[optind - 1]);
            print_usage(argv[0]);
            return 2;

        default:
            fprintf(stderr, "%s: unexpected error from getopt_long\n", argv[0]);
            return 1;
        }
    }

    /* Positional arguments start at argv[optind] */
    if (optind < argc) {
        *input_file = argv[optind];
        optind++;
    } else {
        *input_file = NULL;
    }

    /* Check for additional positional arguments */
    if (optind < argc) {
        fprintf(stderr, "%s: unexpected argument: %s\n", argv[0], argv[optind]);
        print_usage(argv[0]);
        return 2;
    }

    return 0;
}
```

### Complete CLI Application Template

```c
/**
 * @file cliapp.c
 * @brief CLI application template with proper argument parsing.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <getopt.h>
#include <errno.h>

#define PROGRAM_NAME "cliapp"
#define PROGRAM_VERSION "1.0.0"

/* Global verbosity — consider making this part of options struct */
static int g_verbosity = 0;

#define verbose_printf(level, ...) \
    do { if (g_verbosity >= level) fprintf(stderr, __VA_ARGS__); } while(0)

typedef struct {
    bool help;
    bool version;
    int verbosity;
    bool quiet;
    const char* output_file;
    const char* config_file;
    size_t count;
} CliOptions;

static void print_version(void) {
    printf("%s %s\n", PROGRAM_NAME, PROGRAM_VERSION);
}

static void print_usage(const char* program_name, FILE* stream) {
    fprintf(stream,
        "Usage: %s [OPTIONS] INPUT\n"
        "Options:\n"
        "  -h, --help          Show this help message\n"
        "  -V, --version       Show version number\n"
        "  -v                 Increase verbosity\n"
        "  -q                 Quiet mode (suppress output)\n"
        "  -o, --output=FILE  Output to FILE\n"
        "  -c, --config=FILE  Use FILE for configuration\n"
        "  -n, --count=N      Process N items\n",
        program_name);
}

int main(int argc, char** argv) {
    CliOptions opts = {0};
    char* input_file = NULL;

    /* Parse arguments */
    int result = parse_arguments(argc, argv, &opts, &input_file);
    if (result != 0) {
        return result;
    }

    if (opts.help) {
        print_usage(argv[0], stdout);
        return 0;
    }

    if (opts.version) {
        print_version();
        return 0;
    }

    g_verbosity = opts.verbosity;

    if (opts.quiet && opts.verbosity > 0) {
        fprintf(stderr, "Warning: -q and -v used together\n");
    }

    if (input_file == NULL) {
        fprintf(stderr, "Error: INPUT file required\n");
        print_usage(argv[0], stderr);
        return 2;
    }

    /* Application logic */
    verbose_printf(1, "Processing %s\n", input_file);
    if (opts.verbosity >= 2) {
        verbose_printf(2, "Options: output=%s config=%s count=%zu\n",
                       opts.output_file ? opts.output_file : "(stdout)",
                       opts.config_file ? opts.config_file : "(default)",
                       opts.count);
    }

    /* ... actual work ... */

    return 0;
}
```

## Exit Codes

### Rule: Standard exit codes for CLI applications

| Code | Meaning | When to Use |
|------|---------|-------------|
| 0 | Success | Normal completion |
| 1 | General error | Operation failed |
| 2 | Usage error | Invalid arguments, missing required params |
| 3-127 | Specific errors | Application-defined error codes |

```c
/**
 * @file exit_codes.h
 * @brief Exit codes for CLI applications.
 *
 * Standard conventions:
 * - 0: Success
 * - 1: General error
 * - 2: Usage error (invalid arguments)
 * - 3-127: Application-specific errors
 */

/* Range 3-127 available for application-specific errors */

/* Example error codes for a backup utility */
#define EXIT_SUCCESS 0
#define EXIT_GENERAL_ERROR 1
#define EXIT_USAGE_ERROR 2
#define EXIT_FILE_NOT_FOUND 3
#define EXIT_PERMISSION_DENIED 4
#define EXIT_OUT_OF_DISK_SPACE 5
#define EXIT_CORRUPT_DATA 6
#define EXIT_TIMEOUT 7
#define EXIT_SIGNALLED 8

/**
 * Map error codes to exit codes.
 *
 * @param err Application error code
 * @return Exit code suitable for main()
 */
int exit_code_from_error(int err) {
    switch (err) {
    case 0: return EXIT_SUCCESS;
    case ERR_FILE_NOT_FOUND: return EXIT_FILE_NOT_FOUND;
    case ERR_PERMISSION: return EXIT_PERMISSION_DENIED;
    case ERR_NO_SPACE: return EXIT_OUT_OF_DISK_SPACE;
    case ERR_CORRUPT: return EXIT_CORRUPT_DATA;
    default: return EXIT_GENERAL_ERROR;
    }
}
```

## Environment Variables

### Rule: Use environment variables for configuration, not hardcoded paths

```c
/**
 * @file env_config.h
 * @brief Configuration via environment variables.
 *
 * Environment variables are appropriate for:
 * - Path to configuration directory
 * - Debug/logging levels
 * - API keys (with care — prefer config files for secrets)
 * - Feature flags
 */

/**
 * Get environment variable with default.
 *
 * @param name Environment variable name
 * @param default_value Value if variable is not set or empty
 * @return Pointer to value (either from environment or default)
 * @note Return value is borrowed, do not free
 */
const char* env_get(const char* name, const char* default_value) {
    const char* value = getenv(name);
    if (value == NULL || value[0] == '\0') {
        return default_value;
    }
    return value;
}

/**
 * Get environment variable as integer with default.
 *
 * @param name Environment variable name
 * @param default_value Value if variable is not set or invalid
 * @param min Minimum valid value
 * @param max Maximum valid value
 * @return Value clamped to [min, max]
 */
int env_get_int(const char* name, int default_value, int min, int max) {
    const char* value = getenv(name);
    if (value == NULL || value[0] == '\0') {
        return default_value;
    }

    char* endptr;
    long parsed = strtol(value, &endptr, 10);

    if (*endptr != '\0' || parsed < min || parsed > max) {
        fprintf(stderr, "Warning: %s=%s invalid, using default %d\n",
                name, value, default_value);
        return default_value;
    }

    return (int)parsed;
}

/**
 * Get boolean environment variable.
 *
 * @param name Environment variable name
 * @param default_value Value if variable is not set
 * @return true or false
 */
bool env_get_bool(const char* name, bool default_value) {
    const char* value = getenv(name);
    if (value == NULL || value[0] == '\0') {
        return default_value;
    }

    if (strcmp(value, "1") == 0 || strcmp(value, "true") == 0 ||
        strcmp(value, "yes") == 0 || strcmp(value, "on") == 0) {
        return true;
    }
    if (strcmp(value, "0") == 0 || strcmp(value, "false") == 0 ||
        strcmp(value, "no") == 0 || strcmp(value, "off") == 0) {
        return false;
    }

    fprintf(stderr, "Warning: %s=%s invalid, using default %s\n",
            name, value, default_value ? "true" : "false");
    return default_value;
}
```

### Security Considerations for Environment Variables

```c
/**
 * NEVER put secrets in environment variables that are:
 * - Logged or printed in debug output
 * - Passed to child processes unnecessarily
 * - Exported in shell scripts
 *
 * For secrets (API keys, passwords):
 * 1. Use a config file with restricted permissions (600)
 * 2. Use a secure keyring API (if available)
 * 3. Use a secret management service
 */

/**
 * Load configuration from file.
 *
 * @param path Path to config file
 * @return 0 on success, error code on failure
 *
 * @note Config file should have permissions 0600
 */
int load_config(const char* path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        if (st.st_mode & (S_IRWXG | S_IRWXO)) {
            fprintf(stderr, "Warning: %s has insecure permissions (0%o)\n",
                    path, st.st_mode & 0777);
        }
    }
    /* ... load config ... */
}

/**
 * Check environment for debug flags.
 * Never print actual secret values.
 */
void debug_dump_config(void) {
    verbose_printf(1, "CONFIG: cache_dir=%s\n", env_get("CACHE_DIR", "/tmp"));
    verbose_printf(1, "CONFIG: max_connections=%d\n",
                   env_get_int("MAX_CONN", 10, 1, 1000));
    /* Never print API keys, passwords, or tokens */
}
```

## Config File Patterns

### INI File Parser (Simple)

```c
/**
 * @file ini_parser.h
 * @brief Simple INI file parsing.
 *
 * INI format:
 * [section]
 * key=value
 * ; comment
 * # comment
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INI_MAX_LINE 256
#define INI_MAX_SECTION 64
#define INI_MAX_KEY 64
#define INI_MAX_VALUE 256

typedef struct {
    char section[INI_MAX_SECTION];
    char key[INI_MAX_KEY];
    char value[INI_MAX_VALUE];
} IniEntry;

/**
 * Callback for each entry in INI file.
 *
 * @param entry Parsed key-value entry
 * @param user_data User-provided context
 * @return 0 to continue parsing, non-zero to stop
 */
typedef int (*IniCallback)(const IniEntry* entry, void* user_data);

/**
 * Parse an INI file, calling callback for each entry.
 *
 * @param filename Path to INI file
 * @param callback Function to call for each entry
 * @param user_data Context passed to callback
 * @return 0 on success, error code on failure
 */
int ini_parse_file(const char* filename, IniCallback callback, void* user_data) {
    FILE* f = fopen(filename, "r");
    if (f == NULL) {
        return errno;
    }

    char line[INI_MAX_LINE];
    char current_section[INI_MAX_SECTION] = "";

    while (fgets(line, sizeof(line), f) != NULL) {
        /* Remove trailing newline */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[--len] = '\0';
        }
        if (len > 0 && line[len - 1] == '\r') {
            line[--len] = '\0';
        }

        /* Skip empty lines and comments */
        if (len == 0 || line[0] == ';' || line[0] == '#') {
            continue;
        }

        /* Section header */
        if (line[0] == '[') {
            char* end = strchr(line, ']');
            if (end == NULL) {
                fclose(f);
                return EINVAL;
            }
            size_t sec_len = end - line - 1;
            if (sec_len >= INI_MAX_SECTION) {
                sec_len = INI_MAX_SECTION - 1;
            }
            memcpy(current_section, line + 1, sec_len);
            current_section[sec_len] = '\0';
            continue;
        }

        /* Key-value pair */
        char* eq = strchr(line, '=');
        if (eq == NULL) {
            continue;  /* Skip malformed lines */
        }

        IniEntry entry;
        memset(&entry, 0, sizeof(entry));

        size_t key_len = eq - line;
        if (key_len >= INI_MAX_KEY) {
            key_len = INI_MAX_KEY - 1;
        }
        memcpy(entry.key, line, key_len);
        entry.key[key_len] = '\0';

        strncpy(entry.value, eq + 1, INI_MAX_VALUE - 1);
        entry.value[INI_MAX_VALUE - 1] = '\0';

        strncpy(entry.section, current_section, INI_MAX_SECTION - 1);
        entry.section[INI_MAX_SECTION - 1] = '\0';

        if (callback(&entry, user_data) != 0) {
            fclose(f);
            return 1;  /* Callback requested stop */
        }
    }

    fclose(f);
    return 0;
}

/**
 * Example usage: Load config into a structure.
 */
typedef struct {
    const char* name;
    int port;
    bool verbose;
} AppConfig;

int config_callback(const IniEntry* entry, void* user_data) {
    AppConfig* cfg = user_data;

    if (strcmp(entry->section, "app") == 0) {
        if (strcmp(entry->key, "name") == 0) {
            cfg->name = strdup(entry->value);
        } else if (strcmp(entry->key, "port") == 0) {
            cfg->port = atoi(entry->value);
        } else if (strcmp(entry->key, "verbose") == 0) {
            cfg->verbose = (strcmp(entry->value, "true") == 0);
        }
    }

    return 0;
}
```

## Output Formatting

### Rule: Distinguish stdout vs stderr, provide structured output option

```c
/**
 * @file output.h
 * @brief Output formatting utilities.
 *
 * Conventions:
 * - Normal output goes to stdout
 * - Errors and warnings go to stderr
 * - Structured output (JSON, etc.) is optional and controlled by flag
 */

/**
 * Print human-readable status message.
 */
void print_status(const char* format, ...) {
    va_list args;
    va_start(&args, format);
    vfprintf(stdout, format, args);
    va_end(&args);
    fputc('\n', stdout);
}

/**
 * Print error message to stderr.
 */
void print_error(const char* format, ...) {
    fprintf(stderr, "Error: ");
    va_list args;
    va_start(&args, format);
    vfprintf(stderr, format, args);
    va_end(&args);
    fputc('\n', stderr);
}

/**
 * Print verbose message to stderr.
 */
void print_verbose(int level, int current_level, const char* format, ...) {
    if (current_level >= level) {
        fprintf(stderr, "[%d] ", level);
        va_list args;
        va_start(&args, format);
        vfprintf(stderr, format, args);
        va_end(&args);
        fputc('\n', stderr);
    }
}

/**
 * Structured output mode — output as JSON.
 */
#include <stdarg.h>

typedef struct {
    bool json_output;
    FILE* out;
} OutputContext;

void output_json_start(OutputContext* ctx) {
    if (!ctx->json_output) return;
    fprintf(ctx->out, "{\n");
}

void output_json_key_value(OutputContext* ctx, const char* key, const char* value) {
    if (!ctx->json_output) return;
    /* In real implementation, handle escaping, commas, etc. */
    fprintf(ctx->out, "  \"%s\": \"%s\"", key, value);
}

/**
 * Print progress bar to stderr.
 */
void print_progress_bar(size_t current, size_t total) {
    const int width = 50;
    double percent = (double)current / total;
    int filled = (int)(percent * width);

    fprintf(stderr, "\r[");
    for (int i = 0; i < width; i++) {
        if (i < filled) {
            fputc('=', stderr);
        } else if (i == filled) {
            fputc('>', stderr);
        } else {
            fputc(' ', stderr);
        }
    }
    fprintf(stderr, "] %3d%%", (int)(percent * 100));
    if (current == total) {
        fputc('\n', stderr);
    }
}
```

## Signal Handling

### Rule: Handle SIGINT and SIGTERM for graceful shutdown

```c
/**
 * @file signals.h
 * @brief Signal handling for graceful shutdown.
 */

#include <signal.h>
#include <stdbool.h>

/**
 * Flag set by signal handler.
 * Volatile because it's modified from signal context.
 */
static volatile sig_atomic_t g_shutdown_requested = 0;

/**
 * Signal handler — requests shutdown.
 * This function is async-signal-safe.
 */
static void signal_handler(int signum) {
    (void)signum;
    g_shutdown_requested = 1;
}

/**
 * Install signal handlers for graceful shutdown.
 */
void install_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;  /* No SA_RESTART — we want interruptible syscalls */

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

/**
 * Check if shutdown was requested.
 */
bool shutdown_requested(void) {
    return g_shutdown_requested != 0;
}

/**
 * Main loop with signal handling.
 */
int run_main_loop(State* state) {
    install_signal_handlers();

    while (!shutdown_requested()) {
        /* Do work in small chunks to check signal frequently */
        int result = do_work_chunk(state);
        if (result != 0) {
            return result;  /* Actual error, not shutdown */
        }

        /* Check for shutdown between chunks */
        if (shutdown_requested()) {
            break;
        }

        /* Sleep or block with short timeout */
        if (!do_work_available(state)) {
            sleep_ms(100);  /* Yield to allow signal delivery */
        }
    }

    /* Graceful shutdown */
    cleanup(state);
    return 0;
}
```

### Signal-Safe Functions

```c
/**
 * Only use async-signal-safe functions in signal handlers.
 *
 * Safe: write(), _exit(), sigaction(), etc.
 * Unsafe: malloc(), free(), printf(), fprintf(), etc.
 */

/**
 * Async-signal-safe error reporting.
 */
void safe_signal_error(const char* msg) {
    /* write() is async-signal-safe; printf() is not */
    const char* prefix = "Error in signal handler: ";
    write(STDERR_FILENO, prefix, strlen(prefix));
    write(STDERR_FILENO, msg, strlen(msg));
    write(STDERR_FILENO, "\n", 1);
}

/**
 * PROHIBITED: Signal handler with unsafe operations
 */
void bad_signal_handler(int sig) {
    /* NEVER do this in a signal handler */
    printf("Received signal %d\n", sig);  /* UNSAFE */
    fprintf(stderr, "Shutting down...\n");  /* UNSAFE */
    malloc(10);  /* UNSAFE */
    cleanup();  /* Only if cleanup() is async-signal-safe */
}
```

## Checklist

- [ ] `getopt_long()` used for argument parsing
- [ ] `-h`/`--help` displays usage and exits successfully
- [ ] `-V`/`--version` displays version and exits successfully
- [ ] Invalid arguments return exit code 2 and print usage
- [ ] `--` separates options from positional arguments
- [ ] Standard exit codes used (0 success, 1 error, 2 usage)
- [ ] Error messages printed to stderr, not stdout
- [ ] Verbose output controlled by `-v` flag
- [ ] Environment variables used for configuration
- [ ] Config files parsed for complex configuration
- [ ] SIGINT and SIGTERM cause graceful shutdown
- [ ] Signal handlers only use async-signal-safe functions
- [ ] Progress indication for long operations
- [ ] Structured output (JSON) available as option

## Example Prompt Snippets

**Creating a CLI tool:**
```
Create a CLI tool at /projects/csvtool/ with:
- Command line parsing using getopt_long
- -i input, -o output, -v verbose, -h help flags
- Standard exit codes (0 success, 1 error, 2 usage)
- Environment variable for default output format
- INI config file support
- Signal handlers for graceful shutdown
- Progress bar for long operations
```

**Adding structured output:**
```
Add JSON output mode to /projects/cli/
- Add --json flag for structured output
- When --json is set, all output is valid JSON
- Keep human-readable output as default
- Document the JSON schema in comments
```

**Adding config file support:**
```
Add TOML config file support to /projects/app/
- Load config from ~/.config/app.conf
- Command line arguments override config file
- Environment variables override config file
- Document supported config keys
- Validate config on load
```