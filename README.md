# Webserv

**Webserv** is a from-scratch implementation of an **HTTP/1.1 web server in C++98**.  
This project is a deep dive into **network programming**, handling multiple client connections with non-blocking I/O, and processing HTTP requests.  

The server is configurable, can serve static websites, and execute CGI scripts.

---

## ✨ Features

- **HTTP/1.1 Compliant**: Handles `GET`, `POST`, and `DELETE` methods.
- **Non-blocking I/O**: Uses `poll()` to efficiently manage multiple simultaneous client connections without threads.
- **NGINX-inspired Configuration**: Flexible `.conf` file supports multiple virtual servers, custom routes, error pages, and more.
- **Static File Serving**: Serves HTML, CSS, JavaScript, images, and other assets.
- **CGI Execution**: Supports Python and PHP CGI scripts for dynamic content.
- **File Uploads**: Clients can upload files to specified directories.
- **Directory Listing**: Auto-generates directory listings if enabled.
- **HTTP Redirection**: Configurable URL redirection.
- **Custom Error Pages**: Define specific HTML files for error codes.
- **Timeout Handling**: Gracefully closes inactive or timed-out connections.

---

## ⚙️ How It Works

The server architecture is modular and efficient, handling all I/O operations in a **non-blocking** manner.

### 1. Configuration Parsing (Parser)
- Parses a `.conf` file with directives such as `listen`, `host`, `server_name`, and `location` blocks.
- Sets up the server’s behavior and rules.

### 2. Server Initialization (Server)
- Creates listening sockets for each `host:port` pair.
- Sockets are set to non-blocking and monitored by `poll()`.

### 3. Event Loop
- Main loop calls `poll()` to wait for I/O events.

### 4. New Connection
- Incoming connections are `accept()`ed.
- Client sockets are set to non-blocking and added to the `poll()` set.

### 5. Client Data
- On `POLLIN`, the server reads client data.
- Data is parsed into an HTTP request.

### 6. Request Processing (Request)
- `Request` object parses the request line, headers, and body.
- Handles standard and chunked transfer-encoding incrementally.

### 7. Response Logic (Response & CgiHandler)
- Matches the request path to the most specific location block.
- **Static content**: Reads files and sends responses with headers.
- **CGI requests**:  
  - `fork()` + `execve()` to run scripts (Python/PHP).  
  - Pipes manage communication.  
  - CGI environment variables (`QUERY_STRING`, `REQUEST_METHOD`, etc.) are set.
- **File uploads**: Saves request body to configured directory.
- **DELETE requests**: Removes resources from the filesystem.

### 8. Sending the Response
- Writes response to client socket using non-blocking `poll()` with `POLLOUT`.

---

## 🚀 Getting Started

### Prerequisites
- C++ compiler (e.g., `g++`, `clang++`)
- `make`

### Compilation
Clone the repository and run:
``` bash
make
```
This will generate the webserv executable.

### Running the Server

With the default configuration:

```bash
./webserv config/file.conf
```
Default configuration starts servers on:

http://127.0.0.1:8002
http://127.0.0.1:2222

## 🛠️ Configuration Example

Configuration syntax is inspired by NGINX.

```conf
server {
    listen 8002;
    host 127.0.0.1;
    server_name localhost;
    client_max_body_size 3000000;
    root ./;

    # Serve static files
    location / {
        root ./files/;
        allow_methods DELETE POST GET;
        upload_enable on;
        upload_dir ./files/uploads;
        autoindex on;
    }

    # Handle CGI scripts
    location /cgi {
        root ./cgi;
        allow_methods GET POST;
        index index.py;
        cgi_path /usr/bin/python3 /usr/bin/php;
        cgi_ext .py .php;
    }

    # Example redirection
    location /tours {
        return 301 /;
    }
}
```

## 📂 Project Structure

```pgsql
├── Makefile
├── webserv            # Compiled executable
├── config/
│   └── file.conf      # Default configuration file
├── src/
│   ├── main.cpp
│   ├── server.cpp
│   ├── request.cpp
│   ├── response.cpp
│   ├── parser.cpp
│   └── cgi.cpp
├── headers/
│   ├── server.hpp
│   ├── request.hpp
│   ├── response.hpp
│   ├── parser.hpp
│   ├── cgi.hpp
│   └── structs.hpp
├── files/             # Static content
│   ├── index.html
│   ├── uploads/
│   └── error_pages/
└── cgi/               # CGI scripts
    ├── index.py
    └── script2.php
```

## 📌 Notes

Built for C++98 compliance.
Tested with Python and PHP for CGI execution.
Behavior closely mimics NGINX-style configuration.
