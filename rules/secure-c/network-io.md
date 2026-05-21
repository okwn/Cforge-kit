# Secure Network I/O Rules for C

Rules and patterns for secure network programming.

## Core Rules

1. **Always validate and sanitize all input from network**
2. **Use TLS for sensitive connections**
3. **Handle timeouts to prevent resource exhaustion**

## Good Patterns

### 1. Input Validation

```c
// GOOD: Validate all network input
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    uint8_t* data;
    size_t size;
} NetworkBuffer;

bool validate_protocol_header(const uint8_t* data, size_t size) {
    if (data == NULL || size < 4) {
        return false;
    }

    // Check magic number
    if (data[0] != 0xAB || data[1] != 0xCD) {
        return false;  // Invalid protocol
    }

    // Validate length field
    uint16_t payload_len = (data[2] << 8) | data[3];
    if (payload_len > 4096) {
        return false;  // Unreasonably large
    }

    if (size < 4 + payload_len) {
        return false;  // Incomplete packet
    }

    return true;
}

errno_t parse_packet(const uint8_t* data, size_t size,
                     uint16_t* out_cmd, uint16_t* out_len,
                     const uint8_t** out_payload) {
    if (!validate_protocol_header(data, size)) {
        return EINVAL;
    }

    *out_cmd = (data[2] << 8) | data[3];
    size_t payload_len = (data[4] << 8) | data[5];
    *out_len = payload_len;
    *out_payload = data + 6;

    return 0;
}
```

### 2. Bounded Buffer Operations

```c
// GOOD: Safe network buffer operations
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    uint8_t* buffer;
    size_t capacity;
    size_t length;
} RingBuffer;

bool ring_buffer_init(RingBuffer* rb, size_t capacity) {
    if (rb == NULL || capacity == 0 || capacity > 1024*1024) {
        return false;  // Invalid capacity
    }

    rb->buffer = malloc(capacity);
    if (rb->buffer == NULL) {
        return false;
    }

    rb->capacity = capacity;
    rb->length = 0;
    return true;
}

bool ring_buffer_push(RingBuffer* rb, const uint8_t* data, size_t len) {
    if (rb == NULL || data == NULL) {
        return false;
    }

    if (len > rb->capacity) {
        return false;  // Would overflow
    }

    // Refuse to write beyond capacity
    if (rb->length + len > rb->capacity) {
        return false;
    }

    memcpy(rb->buffer + rb->length, data, len);
    rb->length += len;
    return true;
}
```

### 3. Timeout Handling

```c
// GOOD: Set socket timeouts
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <errno.h>

typedef struct {
    int sockfd;
    struct timeval recv_timeout;
    struct timeval send_timeout;
} ConnectedSocket;

errno_t connect_with_timeout(struct sockaddr_in* server_addr,
                             ConnectedSocket* out_conn) {
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        return errno;
    }

    // Set timeout (30 seconds)
    struct timeval tv;
    tv.tv_sec = 30;
    tv.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    if (connect(sockfd, (struct sockaddr*)server_addr,
                sizeof(*server_addr)) < 0) {
        close(sockfd);
        return errno;
    }

    out_conn->sockfd = sockfd;
    out_conn->recv_timeout = tv;
    out_conn->send_timeout = tv;
    return 0;
}
```

### 4. Integer Overflow in Network Parsing

```c
// GOOD: Safe parsing of network integers
#include <stdint.h>
#include <stdbool.h>

bool parse_length_prefixed(const uint8_t* data, size_t avail,
                           size_t* out_len, const uint8_t** out_payload) {
    if (data == NULL || out_len == NULL || out_payload == NULL) {
        return false;
    }

    // Need at least 4 bytes for length prefix
    if (avail < 4) {
        return false;  // Incomplete header
    }

    // Parse length (big-endian)
    uint32_t len = ((uint32_t)data[0] << 24) |
                   ((uint32_t)data[1] << 16) |
                   ((uint32_t)data[2] << 8)  |
                   ((uint32_t)data[3]);

    // Sanity check on length
    if (len > 1024 * 1024) {  // Max 1MB payload
        return false;  // Denial of service prevention
    }

    if (avail < 4 + len) {
        return false;  // Incomplete payload
    }

    *out_len = len;
    *out_payload = data + 4;
    return true;
}
```

## Bad Patterns

### Buffer Overflow in Parsing

```c
// BAD: No bounds check on length
void unsafe_parse(uint8_t* buffer, size_t buf_size,
                  uint8_t cmd, uint8_t len) {
    // Copy len bytes without checking buf_size
    uint8_t temp[256];
    memcpy(temp, buffer, len);  // Overflow if len > 256!
}
```

### No Timeout

```c
// BAD: No timeout on recv
void no_timeout_recv(int sockfd, uint8_t* buf, size_t len) {
    // Could block forever if sender doesn't respond
    ssize_t received = recv(sockfd, buf, len, 0);  // No MSG_DONTWAIT!
}
```

### Unbounded String in Protocol

```c
// BAD: Assumes null-terminated string in network data
void unsafe_parse_string(const uint8_t* data, size_t size) {
    // Assumes data contains null-terminated string
    char* str = (char*)data;
    // No bounds checking on strlen!
    printf("String: %s\n", str);
}
```

## TLS/SSL

```c
// GOOD: Use TLS for sensitive connections
#include <openssl/ssl.h>
#include <openssl/err.h>

SSL_CTX* create_ssl_context(void) {
    const SSL_METHOD* method = TLS_client_method();
    SSL_CTX* ctx = SSL_CTX_new(method);
    if (!ctx) {
        return NULL;
    }

    // Require certificate verification
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);

    // Set minimum TLS version
    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    return ctx;
}

bool connect_secure(SSL_CTX* ctx, int sockfd, SSL** out_ssl) {
    SSL* ssl = SSL_new(ctx);
    if (!ssl) return false;

    SSL_set_fd(ssl, sockfd);

    if (SSL_connect(ssl) != 1) {
        SSL_free(ssl);
        return false;
    }

    *out_ssl = ssl;
    return true;
}
```

## DNS Security

```c
// GOOD: Validate DNS responses
#include <arpa/inet.h>
#include <netdb.h>

bool resolve_and_connect(const char* hostname, uint16_t port,
                         ConnectedSocket* out_conn) {
    struct addrinfo hints, *result, *rp;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    char port_str[8];
    snprintf(port_str, sizeof(port_str), "%u", port);

    if (getaddrinfo(hostname, port_str, &hints, &result) != 0) {
        return false;
    }

    // Try each address
    for (rp = result; rp != NULL; rp = rp->ai_next) {
        if (connect_with_timeout((struct sockaddr_in*)rp->ai_addr,
                                  out_conn) == 0) {
            freeaddrinfo(result);
            return true;
        }
    }

    freeaddrinfo(result);
    return false;
}
```

## Static Analysis

### Clang-Tidy

```bash
clang-tidy -checks='cppcoreguidelines-*,bugprone-*,cert-*,misc-*' src/*.c
```

### Cppcheck

```bash
cppcheck --enable=all --std=c17 --platform=unix64 src/
```

## Audit Checklist

- [ ] All network input validated before processing
- [ ] Buffers bounded to prevent overflow
- [ ] Timeouts set on all network operations
- [ ] TLS used for sensitive connections
- [ ] Integer overflow protected in parsing
- [ ] No sensitive data in logs
- [ ] DNS responses validated