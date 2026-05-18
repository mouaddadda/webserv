NAME        = webserv
CXX         = c++
INC_DIR     = -I inc -I inc/config -I inc/http -I inc/network -I inc/cgi -I inc/utils
CXXFLAGS    = -Wall -Wextra -Werror -std=c++98 $(INC_DIR)

SRC_DIR            = src
CGI_DIR            = $(SRC_DIR)/cgi
CONFIG_DIR    = $(SRC_DIR)/config
HTTP_DIR        = $(SRC_DIR)/http
NETWORK_DIR    = $(SRC_DIR)/network
UTILS_DIR        = $(SRC_DIR)/utils


SRCS = $(SRC_DIR)/main.cpp $(HTTP_DIR)/HttpRequest.cpp $(HTTP_DIR)/HttpParser.cpp $(UTILS_DIR)/StringUtils.cpp \
        $(CONFIG_DIR)/Location_utils.cpp  $(CONFIG_DIR)/LocationConfig.cpp $(CONFIG_DIR)/Server_utils.cpp $(CONFIG_DIR)/ServerConfig.cpp \
        $(NETWORK_DIR)/Socket.cpp $(NETWORK_DIR)/ServerManager.cpp $(NETWORK_DIR)/Client.cpp  $(HTTP_DIR)/Router.cpp $(HTTP_DIR)/BodyTracker.cpp      \
				$(HTTP_DIR)/FileUploader.cpp $(HTTP_DIR)/HttpResponse.cpp  $(HTTP_DIR)/ResponseBuilder.cpp $(CGI_DIR)/CgiHandler.cpp $(UTILS_DIR)/ErrorPageGenerator.cpp \
				$(HTTP_DIR)/SessionManager.cpp $(HTTP_DIR)/AutoIndexGenerator.cpp

OBJS = $(SRCS:.cpp=.o)

%.o: %.cpp
	@$(CXX) $(CXXFLAGS) -c $< -o $@
	@echo "\033[32mCompiling $<...\033[0m"

all : $(NAME)

$(NAME) : $(OBJS)
	@$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)
	@echo "\033[32m\n=== Build Successful! ===\033[0m"
	@echo "\033[36mTo test the program, run:\033[0m"
	@echo "  ./$(NAME) conf/default.conf"
	@echo "\033[32m=========================\n\033[0m"



clean :
	@rm -f $(OBJS)

fclean : clean
	@rm -f $(NAME)

re : fclean all
