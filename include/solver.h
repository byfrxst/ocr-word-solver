#ifndef SOLVER_H
#define SOLVER_H

/*
#define _POSIX_C_SOURCE 200809L
#include <sys/types.h>
if needed to compile with std=c99 later on
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/*
Structure representing the resolved data from the neural network.
Defined by the interface contract for integration between modules.
*/
typedef struct {
    char **grid;
    int grid_rows;
    int grid_cols;
    
    char **words;
    int word_count;
} SolvedData;

/*
Parses the given text file and allocates the SolvedData structure.
For the CLI solver, it populates the grid and its dimensions.
The 'words' array can be left NULL for the first defense.
Returns a pointer to the allocated SolvedData, or NULL on error.
*/
SolvedData *load_grid_from_file(const char *filename);

/*
Frees all dynamically allocated memory associated with SolvedData.
Includes freeing the grid, the words array (if any), and the struct.
Essential to prevent memory leaks with valgrind or address sanitizer.
*/
void free_solved_data(SolvedData *data);

/*
Searches for a word in all 8 directions within the grid.
Uses exact matching first, then falls back to visual-similarity matching
to handle OCR character confusions (e.g. 'O' vs 'Q').
Returns 1 if found (updating coordinates x0, y0, x1, y1), 0 otherwise.
*/
int find_word(SolvedData *data, char *word,
              int *x0, int *y0, int *x1, int *y1);

/*
Searches for a word allowing up to 'max_cost' visually similar substitutions.
Returns 1 if found, 0 otherwise.
*/
int find_word_fuzzy(SolvedData *data, char *word, int max_cost,
                    int *x0, int *y0, int *x1, int *y1);

#endif /* SOLVER_H */