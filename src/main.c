#include "../include/solver.h"
#include "../include/preprocessing.h"
#include "../include/network.h"

int main(int argc, char *argv[])
{
    /*
    argv[0]=programm name
    argv[1]=filename
    argv[2]=word
    --> argc = 3 so
    */
    if (argc != 3)
    {
        fprintf(stderr, "Proper usage is: %s <filename> <word>\n", argv[0]);
        return 1;
    }

    //attempt to parse file and alloc SolvedData struct
    SolvedData *data = load_grid_from_file(argv[1]);
    if (data == NULL)
    {
        fprintf(stderr, "Error: Failed to load grid from %s\n", argv[1]);
        return 1;
    }

    /*
    //debug for wsl
    printf("DEBUG - Rows : %d, Cols : %d\n", data->grid_rows, data->grid_cols);
    for (int i = 0; i < data->grid_rows; i++)
    {
        printf("DEBUG - Row %d : [%s]\n", i, data->grid[i]);
    }
    */


    int x0, y0, x1, y1;

    //search the word and output the expected format
    if (find_word(data, argv[2], &x0, &y0, &x1, &y1))
    {
        //coos of 1st and Lst letters
        printf("(%d,%d)(%d,%d)\n", x0, y0, x1, y1);
    }
    else
    {
        //output when word not on the grid
        printf("Not found\n");
    }


    free_solved_data(data);

    return 0;
}