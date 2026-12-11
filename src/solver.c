#include "../include/solver.h"


void free_solved_data(SolvedData *data)
{
    if (data == NULL)
    {
        return;
    }

    if (data->grid)
    {
        for (int i = 0; i < data->grid_rows; i++)
        {
            free(data->grid[i]);
        }
        free(data->grid);
    }

    if (data->words)
    {
        for (int i = 0; i < data->word_count; i++)
        {
            free(data->words[i]);
        }
        free(data->words);
    }

    free(data);
    return;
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
    ssize_t nread; 

    //1st pass: count grid dimens
    while ((nread = getline(&line, &len, file)) != -1)
    {
        if (rows == 0)
        {
            while (line[cols] != '\n' && line[cols] != '\r' && line[cols] != '\0')
            {
                cols++;
            }
        }
        if (line[0] != '\n' && line[0] != '\r' && line[0] != '\0')
        {
            rows++;
        }
    }

    SolvedData *data = malloc(sizeof(SolvedData));

    if (data == NULL)
    {
        free(line);

        fclose(file);
        return NULL;
    }

    data->grid_rows = rows;
    data->grid_cols = cols;
    data->words = NULL;
    data->word_count = 0;

    data->grid = malloc(rows * sizeof(char *));
    if (data->grid == NULL)
    {
        free(data);
        free(line);

        fclose(file);
        return NULL;
    }

    //2nd pass setup and alloc
    for (int i = 0; i < rows; i++)
    {
        data->grid[i] = calloc((cols + 1), sizeof(char));
        if (data->grid[i] == NULL)
        {
            //clean up prev allocs rows on fails to avoid leaks
            for (int j = 0; j < i; j++)
            {
                free(data->grid[j]);
            }
            free(data->grid);
            free(data);
            free(line);
            fclose(file);
            return NULL;
        }
    }

    fclose(file);
    file = fopen(filename, "r");

    if (file == NULL)
    {
        fprintf(stderr, "Error: Could not reopen file %s\n", filename);

        for (int i = 0; i < rows; i++)
        {
            free(data->grid[i]);
        }

        free(data->grid);
        free(data);
        free(line);

        return NULL;
    }

    //2rd pass: load characters into the matrix
    int current_row = 0;
    while ((nread = getline(&line, &len, file)) != -1 && current_row < rows)
    {
        if (line[0] != '\n' && line[0] != '\r' && line[0] != '\0')
        {
            for (int i = 0; i < cols; i++)
            {
                data->grid[current_row][i] = line[i];
            }
            data->grid[current_row][cols] = '\0';
            current_row++;
        }
    }

    //bcse getline dynamically allocs mem even on failure: must free
    free(line);
    fclose(file);

    return data;
}

//cost 0 if exact match, 1 if visually similar, 100 otherwise
static int char_match_cost(char grid_c, char word_c)
{
    char a = tolower(grid_c);
    char b = tolower(word_c);

    if (a == b)
    {
        return 0;
    }

    if (!isalnum(a) || !isalnum(b))
    {
        return 100;
    }

    //groups of visually similar chars from ocr
    char *groups[] = {
        "oqdcg0",
        "iljt1",
        "mn",
        "uv",
        "brp",
        "ef",
        "sz2",
        "kx",
        "vw",
        NULL
    };

    for (int i = 0; groups[i] != NULL; i++)
    {
        if (strchr(groups[i], (int)a) != NULL &&
            strchr(groups[i], (int)b) != NULL)
        {
            return 1;
        }
    }

    return 100;
}

int find_word_fuzzy(SolvedData *data, char *word, int max_cost,
                    int *x0, int *y0, int *x1, int *y1)
{
    if (data == NULL || word == NULL || max_cost < 0)
    {
        return 0;
    }
    if (x0 == NULL || x1 == NULL || y0 == NULL || y1 == NULL)
    {
        return 0;
    }

    int len = strlen(word);
    if (len == 0)
    {
        return 0;
    }

    int dirs[8][2] = {
        {-1, -1}, {0, -1}, {1, -1},
        {-1, 0},           {1, 0},
        {-1, 1},  {0, 1},  {1, 1}
    };

    for (int y = 0; y < data->grid_rows; y++)
    {
        for (int x = 0; x < data->grid_cols; x++)
        {
            int first_cost = char_match_cost(data->grid[y][x], word[0]);

            //only if 1st letter corresps
            if (first_cost <= max_cost)
            {
                for (int d = 0; d < 8; d++)
                {
                    int k = 1;
                    int match = 1;
                    int cost = first_cost;

                    //while word unfinished and it works
                    while ((k < len) && (match == 1))
                    {
                        int nx = x + k * dirs[d][0];
                        int ny = y + k * dirs[d][1];

                        //verify limits and letter
                        if ((nx >= 0) && (nx < data->grid_cols) &&
                            (ny >= 0) && (ny < data->grid_rows))
                        {
                            cost += char_match_cost(data->grid[ny][nx],
                                                    word[k]);
                            if (cost <= max_cost)
                            {
                                k++;
                            }
                            else
                            {
                                match = 0; //artificial break #nobreaksinloopsforstan
                            }
                        }
                        else
                        {
                            match = 0; //artificial break 2.0
                        }
                    }

                    if ((match == 1) && (k == len))
                    {
                        *x0 = x;
                        *y0 = y;
                        //end coos calc with d
                        *x1 = x + (len - 1) * dirs[d][0];
                        *y1 = y + (len - 1) * dirs[d][1];

                        return 1;
                    }
                }
            }
        }
    }

    return 0;
}

int find_word(SolvedData *data, char *word,
              int *x0, int *y0, int *x1, int *y1)
{
    if (data == NULL || word == NULL)
    {
        return 0;
    }
    if (x0 == NULL || x1 == NULL || y0 == NULL || y1 == NULL)
    {
        return 0;
    }

    int len = strlen(word);
    if (len == 0)
    {
        return 0;
    }

    //set max allowed substitutions based on word len
    int max_cost = 0;
    if (len >= 6)
    {
        max_cost = len / 4;
    }
    else if (len >= 3)
    {
        max_cost = 1;
    }

    //progressive search: exact match first, then fuzzy
    for (int allowed = 0; allowed <= max_cost; allowed++)
    {
        if (find_word_fuzzy(data, word, allowed, x0, y0, x1, y1))
        {
            return 1;
        }
    }

    return 0;
}