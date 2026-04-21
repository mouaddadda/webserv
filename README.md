# 🌐 Webserv

## 📁 Project Structure

This architecture is highly modular and split into clear responsibilities, all adhering to the Orthodox Canonical Form constraint.

```text

├── Makefile             # Compiles the project (NAME, all, clean, fclean, re)
├── README.md            # The master guide to this project!
├── conf/
│   └── default.conf     # The configuration file defining server rules, ports, routes
├── www/                 # The physical root directory for the web server content
│   ├── index.html       # Default static web page
│   ├── error_pages/     # Directory for custom error pages (e.g. 404, 403, 500)
│   ├── uploads/         # Storage location for client file uploads via POST
│   └── cgi-bin/         # Directory where CGI scripts (.php or .py) live
├── inc/                 # The interface directory linking everything (All .hpp files)
│   ├── config/          # Header objects capturing the conf file logic
│   ├── http/            # Header objects modeling Requests and Responses
│   ├── network/         # Header objects defining the Engine (Sockets, ServerManager)
│   ├── cgi/             # Header objects defining dynamic script execution
│   └── utils/           # Stand-alone Toolbox (Strings, Errors, Logs)
└── src/                 # The brain directory where things happen (All .cpp files)
    ├── main.cpp         # Entry point: Wakes up the server, links config to network
    ├── config/          # ConfigParser logic to interpret default.conf
    ├── http/            # Core logic that speaks the "HTTP Language"
    ├── network/         # System calls: poll(), socket(), accept() - non-blocking I/O
    ├── cgi/             # System calls: fork(), execve() to run dynamic programs
    └── utils/           # Helpful utility functions shared across tracks
```

---

## 🧠 Architecture (How It Works)

Here is the life cycle of our web server simplified:

1. **`main.cpp` and `config/` (The Blueprint):** The program starts and reads `conf/default.conf`. The config parser translates that text file into C++ objects so the server knows which ports to open and what rules apply.
2. **`network/` (The Doorman):** It sets up the ports and listens for visitors (clients) using a single non-blocking loop (like `poll()`). Think of it as a juggler that never drops a ball—it manages hundreds of users simultaneously without getting stuck waiting on any single one of them.
3. **`http/` (The Translator):** When a visitor connects, they send a raw text message. This module parses what they want (e.g., "_Give me `index.html`_") and builds the correct standard HTTP response package to send back.
4. **`cgi/` (The Magician):** If the visitor asks for dynamic content (e.g., a python script to process a form), this module kicks in. It creates a sandbox (`fork()` and `execve()`), runs the script, captures its output, and hands it back to the `http` module to send to the client.
5. **`utils/` (The Toolbox):** Shared, pure C++98 helpers working in the background to log clean messages to your terminal (`logger`) and manage annoying string manipulations.
6. **`www/` (The Storefront):** This is the physical directory where all your static files live. When a client requests `index.html`, the server looks here to find it and sends it back.

---
