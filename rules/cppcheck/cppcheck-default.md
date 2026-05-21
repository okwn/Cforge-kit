# Cppcheck Default Configuration
# MVP Default: Balanced checks with minimal false positives

# Enable checks
--enable=all

# Standards
--std=c17
--std=c++17

# Platform (unix64 for Linux/macOS development)
--platform=unix64

# Inconclusive checks (optional - enable for security)
# --inconclusive

# UI
--verbose
--force

# Paths
--check-src-dir=src
--check-build-dir=build
--include=include

# Example good patterns detected:
#
# // GOOD: Proper bounds checking
# void safe_copy(char* dest, size_t dest_size, const char* src) {
#     size_t len = strnlen(src, dest_size);
#     memcpy(dest, src, len);
#     dest[len] = '\0';
# }
#
# // GOOD: NULL check before dereference
# int process(const uint8_t* data, size_t size) {
#     if (data == NULL) return -1;
#     for (size_t i = 0; i < size; ++i) {
#         // Safe access
#     }
#     return 0;
# }
#
# // GOOD: Proper integer overflow check
# bool safe_multiply(size_t* result, size_t a, size_t b) {
#     if (a != 0 && b > SIZE_MAX / a) return false;
#     *result = a * b;
#     return true;
# }

# Example bad patterns detected:
#
# // BAD: Buffer overflow - strcpy has no bounds
# void unsafe(const char* src) {
#     char buf[64];
#     strcpy(buf, src); // Danger!
# }
#
# // BAD: Uninitialized variable
# void demo() {
#     int x;
#     printf("%d", x); // x is uninitialized
# }
#
# // BAD: Memory leak
# char* allocate() {
#     char* p = malloc(64);
#     // Missing free(p) before return
#     return p;
# }
#
# // BAD: Use after free
# void use_after_free() {
#     char* p = malloc(64);
#     free(p);
#     strcpy(p, "test"); // Use of freed memory!
# }
#
# // BAD: Dereferencing NULL
# struct node* find(struct node* head, int val) {
#     while (head) {
#         if (head->value == val) return head;
#         head = head->next;
#     }
#     return NULL; // Returns NULL if not found
# }
# void caller() {
#     struct node* n = find(NULL, 42);
#     printf("%d", n->value); // NULL dereference!
# }

# Suppressions for known issues (add to suppressions.cfg)
# Some patterns may need suppression in specific contexts
# Example suppressions:
# --suppress=unmatchedSuppression:src/legacy/*.c
# --suppress=missingIncludeSystem:*/glibc/*