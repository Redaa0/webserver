NAME = webserv
CFLAGS = -std=c++98  -Wall -Wextra -Werror -g3
MAKEFLAGS = -j

SRC = src/cgi.cpp  src/main.cpp  src/parser.cpp  src/request.cpp  src/response.cpp  src/server.cpp
OBJ = $(SRC:.cpp=.o)
HEADER = headers/active_responses.hpp  headers/cgi.hpp  headers/parser.hpp  headers/request.hpp  headers/response.hpp  headers/server.hpp  headers/structs.hpp


%.o: %.cpp	$(HEADER)
	c++ $(CFLAGS) -c $< -o $@

all: $(NAME)

$(NAME):	$(OBJ)	$(HEADER)
	c++ $(CFLAGS) $(OBJ) -o $(NAME)

clean:
	rm -rf $(OBJ)

fclean: clean
	rm -rf $(NAME)

re:
	make fclean
	make all

.PHONY: all clean fclean re

.SECONDARY: $(OBJ)
