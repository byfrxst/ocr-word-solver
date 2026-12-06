#include <stdio.h>
#include <stdlib.h>
#include "../include/network.h"
#include "../include/gui.h"


//load custom weights file or fallback to default letters/vowels weights
Network *init_default_network(char *custom_weights)
{
    (void)custom_weights;
    return NULL;
}

int main(int argc, char *argv[])
{
    /*
    argv[0] = program name
    argv[1] = optional image path
    argv[2] = optional weights path
    */
    if (argv[1] == NULL)
    {
        fprintf(stderr, "Error: No image path provided\n");
        return 1;
    }
    if (argv[2] == NULL)
    {
        fprintf(stderr, "Error: No weights path provided\n");
        return 1;
    }
    if (argc < 1 || argc > 3)
    {
        fprintf(stderr, "Proper usage is: %s [image_path] [weights_path]\n", argv[0]);
        return 1;
    }

    return 0;
}