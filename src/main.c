#include "../include/solver.h"
#include "../include/preprocessing.h"
#include "../include/network.h"

int main(int argc, char *argv[])
{

    //attempt to parse file and alloc SolvedData struct
    SolvedData *data = load_grid_from_file(argv[1]);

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