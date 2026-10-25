# Compiler, compilation flags and output exe
CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -pedantic -fsanitize=address,undefined -g3 -std=c99 -Wvla
EXEC = solver #can be changed to ocr

# Source and object files
SRC = src/main.c src/solver.c src/preprocessing.c src/network.c
OBJ = src/main.o src/solver.o src/preprocessing.o src/network.o

all: $(OBJ)
	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ)

# cleans .o and solver files
fclean: clean
	rm -f $(EXEC)

# restart total compil from zero
re: fclean all

.PHONY: all clean fclean re