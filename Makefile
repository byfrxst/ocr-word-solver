# Compiler, compilation flags and output executables
CC = gcc
CFLAGS = -Wall -Wextra -Werror -pedantic -g3 -Wvla # -g -fsanitize=address,undefined
EXEC = solver
OCR_EXEC = ocr

# SDL2 flags: pkg-config if available, sdl2-config otherwise
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 SDL2_image 2>/dev/null)
SDL_LIBS := $(shell pkg-config --libs sdl2 SDL2_image 2>/dev/null)
ifeq ($(strip $(SDL_LIBS)),)
SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LIBS := $(shell sdl2-config --libs) -lSDL2_image
endif

# Source and object files

#when every file will have code
#SRC = src/main.c src/solver.c src/preprocessing.c src/network.c
#OBJ = src/main.o src/solver.o src/preprocessing.o src/network.o

# solver program (word search algorithm)
SRC = src/main.c src/solver.c
OBJ = src/main.o src/solver.o

# ocr program (image: loading, preprocessing, detection, cutting)
OCR_SRC = src/ocr.c src/preprocessing.c src/segmentation.c
OCR_OBJ = src/ocr.o src/preprocessing.o src/segmentation.o

all: $(EXEC) $(OCR_EXEC)

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ)

$(OCR_EXEC): $(OCR_OBJ)
	$(CC) $(CFLAGS) -o $(OCR_EXEC) $(OCR_OBJ) $(SDL_LIBS) -lm

# only the image files need the SDL headers
$(OCR_OBJ): IMG_FLAGS = $(SDL_CFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) $(IMG_FLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(OCR_OBJ)

# cleans .o and executables
fclean: clean
	rm -f $(EXEC) $(OCR_EXEC)

# restart total compil from zero
re: fclean all

.PHONY: all clean fclean re

# neural network test
NETWORK_EXEC = test_vowels
NETWORK_OBJ = src/main_test_neural.o src/network.o

network: $(NETWORK_OBJ)
	$(CC) $(CFLAGS) -o $(NETWORK_EXEC) $(NETWORK_OBJ) -lm
	./$(NETWORK_EXEC)

.PHONY: network
