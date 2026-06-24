_This project has been created as part of the 42 curriculum by mdadda, eamchart._

# Webserv

## Description

Webserv is a custom HTTP/1.1 web server developed in C++98.

The goal of the project is to understand how web servers work internally by implementing the core components of HTTP communication without relying on external web server libraries. Instead of using existing solutions such as Nginx, we built our own event-driven server capable of handling multiple clients simultaneously using non-blocking sockets and `epoll`.

The server reads a configuration file describing one or more servers and provides support for:

- Static file serving
- HTTP GET, POST and DELETE methods
- File uploads using `multipart/form-data`
- CGI execution
- Directory listing (autoindex)
- Custom error pages
- HTTP redirects
- Session management using cookies
- Persistent connections (Keep-Alive)

The project follows an event-driven architecture where all network operations are performed through a single `epoll` loop, allowing the server to efficiently handle many connections concurrently.

---

# Features

### Networking

- TCP sockets
- `epoll`-based event loop
- Multiple listening ports

### HTTP

- HTTP/1.1 request parsing
- Header parsing
- Cookie parsing
- Query string support
- Content-Length handling
- Chunked transfer decoding
- Keep-Alive connections

### Routing

- Longest-prefix location matching
- Method restrictions
- Root directives
- Index files
- Redirects

### File Handling

- Static file serving
- MIME type detection
- Autoindex generation
- File deletion through DELETE requests
- Multipart file uploads

### CGI

- CGI script execution
- Request forwarding to CGI processes
- CGI output parsing

### Sessions

- Cookie-based session tracking
- Theme persistence example
- Session creation and validation

---

# Architecture

The server is organized around several core components:

| Component          | Responsibility                            |
| ------------------ | ----------------------------------------- |
| ServerManager      | Main event loop and connection management |
| Socket             | Socket creation, binding and listening    |
| Client             | Represents a connected client             |
| HttpParser         | HTTP request parsing                      |
| HttpRequest        | Stores parsed request data                |
| HttpResponse       | Stores response headers and body          |
| Router             | Route resolution and location matching    |
| ResponseBuilder    | Generates HTTP responses                  |
| FileUploader       | Handle file uploads                       |
| AutoIndexGenerator | Generates directory listings              |
| SessionManager     | Cookie-based session storage              |

### Request Lifecycle

1. A client connects to a listening socket.
2. `epoll` notifies the server of incoming data.
3. The request is parsed incrementally by `HttpParser`.
4. The `Router` resolves the requested resource.
5. The request is processed according to the route configuration.
6. `ResponseBuilder` creates the HTTP response.
7. The response is sent back to the client.
8. The connection is either kept alive or closed.

---

# Instructions

## Compilation

```bash
make
```

## Running the Server

```bash
./webserv config/default.conf
```

Replace `config/default.conf` with the configuration file you want to use.

# Configuration

A configuration file defines:

- Server blocks
- Listening ports
- Host addresses
- Routes
- Allowed HTTP methods
- Root directories
- Index files
- Error pages
- Client body size limits
- CGI handlers
- Redirects
- Autoindex behavior

Example:

```conf
server {
    listen 8080;
    host 127.0.0.1;

    location / {
        root www/;
        index index.html;
        allow_methods GET POST DELETE;
    }
}
```

# Resources

### Web Servers

- MDN What is a Web Server
  https://developer.mozilla.org/en-US/docs/Learn_web_development/Howto/Web_mechanics/What_is_a_web_server

### HTTP Messages

- MDN HTTP Messages
  https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Messages

### HTTP Request Structure

- HTTP.dev HTTP Request Anatomy
  https://http.dev/request

## AI Usage

AI was used for:

- Reviewing architecture ideas
- Understanding HTTP request/response lifecycles.
- Clarifying CGI behavior
- Debugging issues

AI was not used to generate the project architecture or implement the final solution directly. All design decisions, implementation, testing, and integration were completed by us.

---
