#!/usr/bin/env python3
import time
import sys

# time out test

# 1. Send the headers immediately so the server knows it's a valid response
print("HTTP/1.1 200 OK\r")
print("Content-Type: text/plain\r")
print("\r")
sys.stdout.flush() # Flush forces the data into the pipe immediately

print("Starting 30-second simulation...\n")
sys.stdout.flush()

# 2. Simulate a long-running process (e.g., massive database query)
for i in range(1, 7):
    time.sleep(5)
    print(f"[{i * 5}s] Still working...\n")
    sys.stdout.flush()

# 3. The final message
print("CGI finished successfully! (🚨 IF YOU SEE THIS IN YOUR BROWSER, YOUR TIMEOUT FAILED! 🚨)\n")
