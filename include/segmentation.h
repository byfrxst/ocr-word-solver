#ifndef SEGMENTATION_H
#define SEGMENTATION_H

/*
 * Detection and cutting (level 1 images):
 * position of the grid, of the cells, of the letters in the grid,
 * of the word list, of the words and of the letters of each word.
 */

#include "character_image.h"
#include "preprocessing.h"

/* Rectangle in pixels: top-left corner (x, y), width w, height h. */
typedef struct
{
    int x;
    int y;
    int w;
    int h;
} Box;

/* One word of the list. */
typedef struct
{
    Box box;          /* bounding box of the whole word */
    int letter_count;
    Box *letters;     /* bounding box of each letter, left to right */
} WordBox;

/* Everything that was found on the image. */
typedef struct
{
    Box grid;          /* bounding box of the grid */
    int rows;
    int cols;
    Box *cells;        /* rows * cols cells, cells[row * cols + col] */
    Box *grid_letters; /* letter of each cell (w == 0 if empty) */

    Box list;          /* bounding box of the word list */
    int word_count;
    WordBox *words;    /* words of the list, from top to bottom */
} Layout;

/* Finds the grid, its cells and letters, the word list, its words
   and their letters. Returns NULL if no grid was found. */
Layout *detect_layout(const BinaryImage *img);

void free_layout(Layout *layout);

/* Prints what was found (positions and sizes) on stdout. */
void print_layout(const Layout *layout);

/* Draws the detected boxes on a copy of the image:
   grid in red, grid letters in green, word list in orange,
   words in blue, letters of the words in magenta. */
struct SDL_Surface *draw_layout(struct SDL_Surface *image,
                                const Layout *layout);

/* Saves every letter as a separate image:
   dir/grid/row_RR_col_CC.png and dir/words/word_WW_letter_LL.png.
   Returns the number of saved images, or -1 on error. */
int save_letters(const BinaryImage *img, const Layout *layout,
                 const char *dir);

/* Cuts one letter and normalizes it for the neural network:
   CHARACTER_SIZE x CHARACTER_SIZE, centered, aspect ratio kept. */
CharacterImage *extract_character(const BinaryImage *img, Box box);

void free_character(CharacterImage *character);

/* Prints a CharacterImage as text ('#' = ink, '.' = background). */
void print_character(const CharacterImage *character);

/* Creates a directory (no error if it already exists).
   Returns 0 on success, -1 on error. */
int make_directory(const char *path);

#endif /* SEGMENTATION_H */
