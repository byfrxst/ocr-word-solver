# Compiler, compilation flags and output executables
CC = gcc
CFLAGS = -Wall -Wextra -Werror -pedantic -g3 -Wvla -Iinclude
EXEC = solver
OCR_EXEC = ocr
NET_EXEC = network
# APP_EXEC = app

# SDL2 flags
SDL_CFLAGS = `pkg-config --cflags sdl2 SDL2_image`
SDL_LIBS = `pkg-config --libs sdl2 SDL2_image`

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

# pipeline bridge (image -> network -> solver)
PIPE_SRC = src/pipeline.c
PIPE_OBJ = $(PIPE_SRC:.c=.o)

# full graphical app (uncomment when gui.c and main_app.c are ready)
# APP_SRC = src/gui.c src/main_app.c
# APP_OBJ = $(APP_SRC:.c=.o)
# APP_DEPS = src/solver.o src/preprocessing.o src/segmentation.o \
#            src/network.o $(PIPE_OBJ) $(APP_OBJ)

all: $(EXEC) $(OCR_EXEC) $(NET_EXEC) $(PIPE_OBJ)

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

$(OCR_EXEC): $(OCR_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(SDL_LIBS) -lm

$(NET_EXEC): $(NET_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ -lm

# $(APP_EXEC): $(APP_DEPS)
# 	$(CC) $(CFLAGS) -o $@ $^ $(SDL_LIBS) -lm

# only the files using SDL need the SDL headers
$(OCR_OBJ) $(PIPE_OBJ): IMG_FLAGS = $(SDL_CFLAGS)
# $(APP_OBJ): IMG_FLAGS = $(SDL_CFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) $(IMG_FLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(OCR_OBJ) $(NET_OBJ) $(PIPE_OBJ)
# 	rm -f $(APP_OBJ)

# cleans .o and executables
fclean: clean
	rm -f $(EXEC) $(OCR_EXEC) $(NET_EXEC)
# 	rm -f $(APP_EXEC)

# restart total compil from zero
re: fclean all

.PHONY: all clean fclean re