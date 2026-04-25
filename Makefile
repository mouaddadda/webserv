NAME        = webserv
CXX         = c++
INC_DIR     = -I inc -I inc/config -I inc/http -I inc/network -I inc/cgi -I inc/utils
CXXFLAGS    = -Wall -Wextra -Werror -std=c++98 $(INC_DIR)

SRC_DIR			= src
CGI_DIR			= $(SRC_DIR)/cgi
CONFIG_DIR	= $(SRC_DIR)/config
HTTP_DIR		= $(SRC_DIR)/http
NETWORK_DIR	= $(SRC_DIR)/network
UTILS_DIR		= $(SRC_DIR)/utils


SRCS = $(SRC_DIR)/main.cpp \
	$(wildcard $(CONFIG_DIR)/*.cpp) \
	$(HTTP_DIR)/HttpRequest.cpp $(HTTP_DIR)/HttpParser.cpp \
	$(UTILS_DIR)/StringUtils.cpp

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
