NAME = ft_irc
FLAGS = -Wall -Wextra -Werror -std=c++98
SRCS = main.cpp Server.cpp Client.cpp Channel.cpp 
OBJS = $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	g++ $(FLAGS) -o $(NAME) $(OBJS)

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re