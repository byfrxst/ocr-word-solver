#include "../include/solver.h"

/*Helper function to safely allocate memory and avoid silent failures*/
/*if (ptr==NULL) return NULL does not work bcse it creates a memory leak*/
void *safe_malloc(size_t size)
{
    void *ptr = malloc(size);
    if (!ptr)
    {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

void free_solved_data(SolvedData *data)
{
    if (!data)
        return;

    if (data->grid)
    {
        for (int i = 0; i < data->grid_rows; i++)
            free(data->grid[i]);
        free(data->grid);
    }

    if (data->words)
    {
        for (int i = 0; i < data->word_count; i++)
            free(data->words[i]);
        free(data->words);
    }

    free(data);
}

SolvedData *load_grid_from_file(const char *filename)
{
    if (filename == NULL)
    {
        fprintf(stderr, "Error: Filename is NULL\n");
        return NULL;
    }
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        fprintf(stderr, "Error: Could not open file %s\n", filename);
        return NULL;
    }
    int rows = 0;
    int cols = 0;

    char *line = NULL;
    size_t len = 0;
    ssize_t read;

    int read = 0;
    while (read != -1)
    {
        read = getline(&line, &len, file);
        
    }

}

int find_word(const SolvedData *data, const char *word, int *x0, int *y0, int *x1, int *y1)
{

}
