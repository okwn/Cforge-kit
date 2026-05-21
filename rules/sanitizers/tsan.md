# ThreadSanitizer (TSan) Configuration

TSan detects data races and thread safety issues:
- Simultaneous read/write to shared data
- Write/write conflicts
- Missing synchronization
- Deadlocks (via lock ordering)

## Compiler Flags

### GCC/Clang

```bash
# Compilation with TSan
gcc -fsanitize=thread -g -O1 program.c -o program

# For better performance (with O2)
gcc -fsanitize=thread -g -O2 -fPIC program.c -o program
```

## CMake Integration

```cmake
# Thread sanitizer (only for debug/CI)
if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR ENABLE_TSAN)
    add_compile_options(
        -fsanitize=thread
        -g
        -O1  # TSan requires O1 minimum
    )
    add_link_options(-fsanitize=thread)
endif()
```

## Important Notes

1. **TURN OFF OTHER SANITIZERS** - ASan and TSan conflict
2. **Use `-O1` or higher** - TSan requires optimization
3. **Use `-fPIC`** - Required for shared libraries
4. **Compile ALL files with TSan** - Mixing sanitized/unsanitized code causes false positives

## Detection Capabilities

### Data Race

```c
// DETECTED: Write-write race
// Thread 1                    // Thread 2
void* thread1(void* arg) {     void* thread2(void* arg) {
    int* x = arg;                  int* x = arg;
    *x = 1;                        *x = 2;  // RACE!
}                              }

// DETECTED: Read-write race
// Thread 1                    // Thread 2
void* reader(void* arg) {      void* writer(void* arg) {
    int* x = arg;                  int* x = arg;
    printf("%d\n", *x);            *x = 42;  // RACE!
}                              }
```

### Missing Synchronization

```c
// DETECTED: Missing mutex lock
pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
int shared = 0;

// Thread 1                    // Thread 2
void* inc(void* arg) {        void* dec(void* arg) {
    shared++;  // RACE!         shared--;  // RACE!
}                              }
```

### Lock Ordering Issues

```c
// DETECTED: Potential deadlock (inconsistent lock ordering)
pthread_mutex_t mu1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mu2 = PTHREAD_MUTEX_INITIALIZER;

// Thread 1                    // Thread 2
void* lock_ab(void* arg) {    void* lock_ba(void* arg) {
    pthread_mutex_lock(&mu1);     pthread_mutex_lock(&mu2);
    pthread_mutex_lock(&mu2);     pthread_mutex_lock(&mu1);  // DEADLOCK RISK
    // work...                    // work...
    pthread_mutex_unlock(&mu2);   pthread_mutex_unlock(&mu1);
    pthread_mutex_unlock(&mu1);   pthread_mutex_unlock(&mu2);
}                              }
```

### Atomic Violations

```c
// DETECTED: Non-atomic read-modify-write
volatile int counter = 0;

// Thread 1                    // Thread 2
counter++;  // RACE!            counter++;  // RACE!
// Equivalent to:               // Equivalent to:
//   int tmp = counter;         //   int tmp = counter;
//   tmp = tmp + 1;             //   tmp = tmp + 1;
//   counter = tmp;             //   counter = tmp;
// Lost updates possible!
```

## Good Patterns

### Proper Mutex Usage

```c
pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
int shared = 0;

// Thread 1                    // Thread 2
pthread_mutex_lock(&mu);      pthread_mutex_lock(&mu);
shared++;                     shared--;
pthread_mutex_unlock(&mu);    pthread_mutex_unlock(&mu);
```

### Atomic Operations

```c
#include <stdatomic.h>

atomic_int counter = ATOMIC_VAR_INIT(0);

// Thread 1                    // Thread 2
atomic_fetch_add(&counter, 1);  atomic_fetch_add(&counter, -1);
// Atomic read-modify-write!
```

### Thread-Local Storage

```c
// Thread-local variables
__thread int thread_local_data = 0;

// Or with C11
_Thread_local int tls_value = 0;

// Each thread has its own copy - no synchronization needed
```

### Proper Lock Ordering

```c
pthread_mutex_t mu1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mu2 = PTHREAD_MUTEX_INITIALIZER;

// Always acquire in consistent order
void safe_work() {
    pthread_mutex_lock(&mu1);  // Always lock mu1 first
    pthread_mutex_lock(&mu2);  // Then mu2
    // work...
    pthread_mutex_unlock(&mu2);
    pthread_mutex_unlock(&mu1);
}
```

## Environment Variables

```bash
# History size for better traces
TSAN_OPTIONS=history_size=7

# Exit on first race
TSAN_OPTIONS=halt_on_error=1

# Separate logging
TSAN_OPTIONS=log_path=/tmp/tsan
```

## Suppressions

```bash
# tsan.supp
# Suppress known benign races
race:legacy_global_state
race:logging_buffer
race:stats_counter
```

## Limitations

1. **No ASan together** - Can't use both sanitizers
2. **Global symbols** - May cause false positives
3. **Signal handlers** - Race detection in signal handlers is limited
4. **Hybrid thread models** - May miss issues with fibers/coroutines