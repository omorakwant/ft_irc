NAME        = ircserv

CXX         = c++
CXXFLAGS    = -Wall -Wextra -Werror -std=c++98

SRCS_DIR    = src
OBJS_DIR    = obj

SRCS        = $(SRCS_DIR)/main.cpp \
              $(SRCS_DIR)/Server.cpp \
              $(SRCS_DIR)/Client.cpp \
              $(SRCS_DIR)/Channel.cpp \
              $(SRCS_DIR)/Parser.cpp

OBJS        = $(SRCS:$(SRCS_DIR)/%.cpp=$(OBJS_DIR)/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(NAME) $(OBJS)

$(OBJS_DIR)/%.o: $(SRCS_DIR)/%.cpp
	@mkdir -p $(OBJS_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJS_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re