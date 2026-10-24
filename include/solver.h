#ifndef SOLVER_H
#define SOLVER_H

/*
Structure representing the word search grid.
Contains the 2D array of characters and its dimensions.
*/
typedef struct {
    char **matrix;
    int rows;
    int cols;
} Grid;

/*
Parses the given text file and allocates the grid structure.
Counts the dimensions to safely allocate the 2D character array.
Returns a pointer to the newly allocated Grid, or NULL on error.
*/
Grid *load_grid(const char *filename);

/*
Frees all dynamically allocated memory associated with the given grid.
Prevents memory leaks (to be tested with valgrind).
*/
void free_grid(Grid *grid);

/*
Searches for a word in all 8 directions within the grid.
Starts by finding the first letter, then explores vectors.
Word matching is case-insensitive.
Returns 1 if found (updating coordinates x0, y0, x1, y1), 0 otherwise.
*/
int find_word(const Grid *grid, const char *word, int *x0, int *y0, int *x1, int *y1);

#endif /* !SOLVER_H */