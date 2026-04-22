# 42 School C++ Review Guidelines

1. The code MUST strictly comply with the C++98 standard. You MUST flag any modern C++ features (like `auto`, smart pointers, `<thread>`, etc.).
2. Aggressively flag any memory leaks, uninitialized variables, and missing `delete` calls.
3. Check socket multiplexing logic (select/poll/epoll). Ensure non-blocking I/O is handled correctly and no sockets are left hanging.
4. Keep feedback concise and directly tied to the line of code.
5. Avoid suggesting any C++11 or later features, even if they would improve the code. Focus on C++98-compliant solutions.
6. If the code is well-written and adheres to C++98 standards, provide positive reinforcement, but do not hesitate to point out any minor issues or potential improvements within the constraints of C++98.
