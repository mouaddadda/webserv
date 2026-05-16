import os
import sys

# 1. Read the Environment Variables
method = os.environ.get("REQUEST_METHOD", "UNKNOWN")
query = os.environ.get("QUERY_STRING", "UNKNOWN")

# 2. Read the Body from standard input (the pipe!)
# We only read the exact amount of bytes specified by CONTENT_LENGTH
content_length = int(os.environ.get("CONTENT_LENGTH", 0))
body = sys.stdin.read(content_length)

# 3. Output the HTTP Response (This goes back through the pipe to C++)
print("HTTP/1.1 200 OK\r")
print("Content-Type: text/html\r")
print("\r")
print(f"CGI Execution Successful!")
print(f"Method used: {method}")
print(f"Query string: {query}")
print(f"Body received: {body}")

