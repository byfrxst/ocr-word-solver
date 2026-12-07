#include <stdio.h>
#include <stdlib.h>
#include "../include/network.h"
#include "../include/gui.h"


//load custom weights file or fallback to default letters/vowels weights
Network *init_default_network(char *custom_weights)
{
    //try user-provided weights path first (26 letters then 5 vowels)
    if (custom_weights != NULL)
    {
        int sizes_26[3] = {256, 64, 26};
        Network *net = create_network(3, sizes_26);
        if (net != NULL && load_weights(net, custom_weights))
        {
            return net;
        }
        free_network(net);

        int sizes_5[3] = {256, 32, 5};
        net = create_network(3, sizes_5);
        if (net != NULL && load_weights(net, custom_weights))
        {
            return net;
        }
        free_network(net);
    }

    //try default 26-letter weights file
    int sizes_26[3] = {256, 64, 26};
    Network *net = create_network(3, sizes_26);
    if (net != NULL && load_weights(net, "letters_16x16.weights"))
    {
        return net;
    }
    free_network(net);

    //try default 5-vowel weights file
    int sizes_5[3] = {256, 32, 5};
    net = create_network(3, sizes_5);
    if (net != NULL && load_weights(net, "vowels_16x16.weights"))
    {
        return net;
    }
    free_network(net);

    //fallback to uninitialized 26-letter network
    return create_network(3, sizes_26);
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