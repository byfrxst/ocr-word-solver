/* The goal of this file is to test the neural network implementation by training it to recognize 5 different vowels (A, E, I, O, U) represented as 16x16 pixel images. The network consists of an input layer with 256 neurons (one for each pixel), a hidden layer with 32 neurons, and an output layer with 5 neurons (one for each vowel). The training process involves generating synthetic vowel images, performing forward and backward propagation, and adjusting the weights of the network based on the error between the predicted and target outputs. After training, the network is tested on the same dataset to evaluate its performance in recognizing the vowels.
 */

#include <stdio.h>
#include <stdlib.h>
#include "network.h"

#define WIDTH 16
#define HEIGHT 16
#define INPUT_SIZE (WIDTH * HEIGHT)
#define NUM_CLASSES 5

void generate_vowel(double *pixels, int v)
{
    int i = 0;
    while (i < INPUT_SIZE)
    {
        pixels[i] = 0.0;
        i++;
    }

    if (v == 0)
    {
        pixels[2 * WIDTH + 8] = 1.0;
        pixels[3 * WIDTH + 7] = 1.0;
        pixels[3 * WIDTH + 9] = 1.0;
        pixels[4 * WIDTH + 6] = 1.0;
        pixels[4 * WIDTH + 10] = 1.0;
        pixels[5 * WIDTH + 6] = 1.0;
        pixels[5 * WIDTH + 10] = 1.0;
        pixels[6 * WIDTH + 6] = 1.0;
        pixels[6 * WIDTH + 7] = 1.0;
        pixels[6 * WIDTH + 8] = 1.0;
        pixels[6 * WIDTH + 9] = 1.0;
        pixels[6 * WIDTH + 10] = 1.0;
    }
    else if (v == 1)
    {
        pixels[2 * WIDTH + 5] = 1.0;
        pixels[2 * WIDTH + 6] = 1.0;
        pixels[2 * WIDTH + 7] = 1.0;
        pixels[3 * WIDTH + 5] = 1.0;
        pixels[4 * WIDTH + 5] = 1.0;
        pixels[4 * WIDTH + 6] = 1.0;
        pixels[5 * WIDTH + 5] = 1.0;
        pixels[6 * WIDTH + 5] = 1.0;
        pixels[6 * WIDTH + 6] = 1.0;
        pixels[6 * WIDTH + 7] = 1.0;
    }
    else if (v == 2)
    {
        pixels[2 * WIDTH + 7] = 1.0;
        pixels[2 * WIDTH + 8] = 1.0;
        pixels[3 * WIDTH + 7] = 1.0;
        pixels[3 * WIDTH + 8] = 1.0;
        pixels[4 * WIDTH + 7] = 1.0;
        pixels[4 * WIDTH + 8] = 1.0;
        pixels[5 * WIDTH + 7] = 1.0;
        pixels[5 * WIDTH + 8] = 1.0;
        pixels[6 * WIDTH + 7] = 1.0;
        pixels[6 * WIDTH + 8] = 1.0;
    }
    else if (v == 3)
    {
        pixels[2 * WIDTH + 6] = 1.0;
        pixels[2 * WIDTH + 7] = 1.0;
        pixels[3 * WIDTH + 5] = 1.0;
        pixels[3 * WIDTH + 9] = 1.0;
        pixels[4 * WIDTH + 5] = 1.0;
        pixels[4 * WIDTH + 9] = 1.0;
        pixels[5 * WIDTH + 6] = 1.0;
        pixels[5 * WIDTH + 7] = 1.0;
    }
    else if (v == 4)
    {
        pixels[2 * WIDTH + 5] = 1.0;
        pixels[2 * WIDTH + 9] = 1.0;
        pixels[3 * WIDTH + 5] = 1.0;
        pixels[3 * WIDTH + 9] = 1.0;
        pixels[4 * WIDTH + 5] = 1.0;
        pixels[4 * WIDTH + 9] = 1.0;
        pixels[5 * WIDTH + 6] = 1.0;
        pixels[5 * WIDTH + 7] = 1.0;
        pixels[5 * WIDTH + 8] = 1.0;
    }
}

int main()
{
    int layer_sizes[] = {INPUT_SIZE, 32, NUM_CLASSES};
    Network *net = create_network(3, layer_sizes);
    if (!net)
    {
        return 1;
    }

    double *pixels = malloc(INPUT_SIZE * sizeof(double));
    if (!pixels)
    {
        free_network(net);
        return 1;
    }

    int dataset_size = 5;
    double **inputs = malloc(dataset_size * sizeof(double *));
    double **targets = malloc(dataset_size * sizeof(double *));

    int v = 0;
    while (v < dataset_size)
    {
        inputs[v] = malloc(INPUT_SIZE * sizeof(double));
        targets[v] = calloc(NUM_CLASSES, sizeof(double));

        generate_vowel(inputs[v], v);

        targets[v][v] = 1.0;
        v++;
    }

    int epoch = 0;
    while (epoch < 100000)
    {
        int i = 0;
        while (i < dataset_size)
        {
            forward_propagation(net, inputs[i]);
            backward_propagation(net, targets[i], 0.1);
            i++;
        }
        epoch++;
    }

    char vowels[5] = {'A', 'E', 'I', 'O', 'U'};
    int test_i = 0;
    while (test_i < dataset_size)
    {
        double *outputs = forward_propagation(net, inputs[test_i]);
        printf("Lettre : %c\n", vowels[test_i]);
        int c = 0;
        while (c < NUM_CLASSES)
        {
            printf("  -> %c : %.2f%%\n", vowels[c], outputs[c] * 100.0);
            c++;
        }
        printf("\n");
        test_i++;
    }

    free(pixels);
    int free_i = 0;
    while (free_i < dataset_size)
    {
        free(inputs[free_i]);
        free(targets[free_i]);
        free_i++;
    }
    free(inputs);
    free(targets);
    free_network(net);

    return 0;
}