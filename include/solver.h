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
Starts by finding the first letter, then explores vectors.
Word matching must be case-insensitive.
Returns 1 if found (updating coordinates x0, y0, x1, y1), 0 otherwise.
*/
int find_word(const SolvedData *data, const char *word, int *x0, int *y0, int *x1, int *y1);

#endif /* SOLVER_H */