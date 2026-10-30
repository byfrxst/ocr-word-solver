# Compiler, compilation flags and output executables
CC = gcc
CFLAGS = -Wall -Wextra -Werror -pedantic -g3 -Wvla -Iinclude
EXEC = solver
OCR_EXEC = ocr
NET_EXEC = network

# SDL2 flags: pkg-config if available, sdl2-config otherwise
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 SDL2_image 2>/dev/null)
SDL_LIBS := $(shell pkg-config --libs sdl2 SDL2_image 2>/dev/null)
ifeq ($(strip $(SDL_LIBS)),)
SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LIBS := $(shell sdl2-config --libs) -lSDL2_image
endif

# Source and object files

# solver program (word search algorithm)
SRC = src/main.c src/solver.c
OBJ = $(SRC:.c=.o)

# ocr program (image: loading, preprocessing, detection, cutting)
OCR_SRC = src/ocr.c src/preprocessing.c src/segmentation.c
OCR_OBJ = $(OCR_SRC:.c=.o)

# network program (neural network standalone training/test)
NET_SRC = src/network.c src/main_test_neural.c
NET_OBJ = $(NET_SRC:.c=.o)

all: $(EXEC) $(OCR_EXEC) $(NET_EXEC)

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

$(OCR_EXEC): $(OCR_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(SDL_LIBS) -lm

$(NET_EXEC): $(NET_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ -lm

network: $(NET_EXEC)

# only the image files need the SDL headers
$(OCR_OBJ): IMG_FLAGS = $(SDL_CFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) $(IMG_FLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(OCR_OBJ) $(NET_OBJ)

# cleans .o and executables
fclean: clean
	rm -f $(EXEC) $(OCR_EXEC) $(NET_EXEC)

# restart total compil from zero
re: fclean all

.PHONY: all clean fclean re network