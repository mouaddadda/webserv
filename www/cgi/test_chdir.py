#!/usr/bin/env python3
import os
import sys

# Standard CGI Header
print("Content-Type: text/plain\r\n\r\n", end="")

print("=== CGI Environment ===")
print(f"Current Working Directory: {os.getcwd()}")
print(f"Script Path: {os.path.abspath(__file__)}")
print("=======================\n")

# Attempt to open a local file using a RELATIVE path
try:
    with open("secret.txt", "r") as file:
        print("READING secret.txt:")
        print(file.read())
except FileNotFoundError:
    print("ERROR: Could not find 'secret.txt'!")
    print("The webserver did NOT change to the script's directory before execve().")

print("\n=== POST BODY ===")
# Read the piped body
body = sys.stdin.read()
print(body if body else "No body received.")