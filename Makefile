# Compiler, compilation flags and output exe
CC = gcc
CFLAGS = -Wall -Wextra -Werror -pedantic -g3 -Wvla # -g -fsanitize=address,undefined
EXEC = solver #can be changed to ocr

# Source and object files

#when every file will have code
#SRC = src/main.c src/solver.c src/preprocessing.c src/network.c
#OBJ = src/main.o src/solver.o src/preprocessing.o src/network.o

#to test only one part
SRC = src/main.c src/solver.c
OBJ = src/main.o src/solver.o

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

#neural network test
NETWORK_EXEC = test_vowels
NETWORK_OBJ = src/main_test_neural.o src/network.o

network: $(NETWORK_OBJ)
	$(CC) $(CFLAGS) -o $(NETWORK_EXEC) $(NETWORK_OBJ) -lm
	./$(NETWORK_EXEC)

.PHONY: all clean fclean re network