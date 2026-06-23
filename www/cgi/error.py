#!/usr/bin/env python3

# Sending headers won't even work because the script won't run
print("HTTP/1.1 200 OK\r")
print("Content-Type: text/plain\r")
print("\r")

# Missing the closing parenthesis! 
# Python will throw a SyntaxError and exit with status 1
print("This will crash"
