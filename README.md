```markdown
# microc-http

Minimalist single-threaded HTTP/1.1 server written in pure C with callback-based routing and non-blocking I/O using select().

## Features

- Pure C implementation (C99), no external dependencies
- HTTP/1.1 request parsing (GET method support)
- Callback-based routing system with dynamic route registration
- Non-blocking I/O multiplexing via select()
- Basic response helpers: JSON, HTML, plain text
- Error handling: 400 Bad Request, 404 Not Found, 405 Method Not Allowed
- SO_REUSEADDR socket option for quick restarts
- Connection: close semantics (HTTP/1.1 compatible)

## Build and Run

### Requirements
- POSIX-compliant OS (Linux, macOS, BSD)
- GCC or Clang with C99 support

### Compilation
```bash
gcc -std=c99 -Wall -Wextra -O2 -o microc-http main.c
```

### Run
```bash
./a.out
```

Server starts on port 8080. Test with curl:
```bash
curl http://localhost:8080/hello
curl http://localhost:8080/users/all
curl http://localhost:8080/about
```

## Routing API

Register custom endpoints at runtime:

```c
void register_route(const char *path, route_handler_t handler);
```

Example handler:
```c
void my_handler(int client_fd) {
    send_response(client_fd, "text/plain", "Custom response");
}

// Registration in main()
register_route("/custom", my_handler);
```

Handler signature:
```c
typedef void (*route_handler_t)(int client_fd);
```

## Response Helpers

```c
// Send formatted HTTP response
void send_response(int client_fd, const char *content_type, const char *body);

// Send error response with status code
void send_error(int client_fd, int code, const char *message);
```

## Project Structure

```
microc-http/
├── main.c          # Server implementation
├── README.md       # Documentation
└── .gitignore      # Build artifacts and IDE files
```

## Limitations

- Single-threaded: handles one request at a time per connection
- Supports only GET method (extension point for POST/PUT)
- No persistent connections (Connection: close)
- No HTTPS/TLS support
- Fixed buffer size (4096 bytes) for request body
- Static route table (max 10 routes, configurable)

These constraints are intentional for educational clarity and minimal footprint.

## Learning Outcomes

This project demonstrates:
- Raw socket programming with BSD sockets API
- HTTP protocol basics: request line, headers, status codes
- I/O multiplexing pattern with select()
- Function pointer callbacks for extensible design
- Memory-safe string handling in C

## License

MIT License
```