# #!/usr/bin/env python3

# # Sending headers won't even work because the script won't run
# print("HTTP/1.1 200 OK\r")
# print("Content-Type: text/plain\r")
# print("\r")

# # Missing the closing parenthesis! 
# # Python will throw a SyntaxError and exit with status 1
# print("This will crash"

#!/usr/bin/env python3
import sys
# Send Headers

print("Content-Type: text/html\r\n\r\n", end="")

sys.stdout.flush()

# Send 1GB of data in small 64KB chunks
# This will NEVER cause a MemoryError because we only keep 64KB in RAM at a time

chunk = "A" * 65536

for _ in range(16384): # 16384 * 64KB = 1GB
    sys.stdout.write(chunk)

sys.stdout.flush()