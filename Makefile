NAME        = webserv
CXX         = c++
CXXFLAGS    = -Wall -Wextra -Werror -std=c++98
INC_DIR     = -I inc -I inc/config -I inc/http -I inc/network -I inc/cgi -I inc/utils

CGI_DIR			= cgi
CONFIG_DIR	= config
HTTP_DIR		= http
NETWORK_DIR	= network
UTILS_DIR		= utils
SRC_DIR			= src

SRCS = $(SRC_DIR)/main.cpp \
	$(wildcard $(SRC_DIR)/$(CONFIG_DIR)/*.cpp)

OBJS        = $(SRCS:.cpp=.o)

all : $(NAME)

$(NAME) : $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INC_DIR) -c $< -o $@

clean :
	rm -f $(OBJS)

fclean : clean
	rm -f $(NAME)

re : fclean all
