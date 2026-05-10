#include <exception>
#include <string>

class CGIException : public std::exception
{
private:
    std::string msg;
    int code;

public:
    CGIException(int error_code, const std::string &message)
        : msg(message), code(error_code) {}

    virtual ~CGIException() throw() {}

    const char *what() const throw()
    {
        return msg.c_str();
    }

    int getCode() const
    {
        return code;
    }
};