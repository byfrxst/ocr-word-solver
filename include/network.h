#ifndef NETWORK_H
#define NETWORK_H

#include <stddef.h>

// Structure defining the character image coming from the preprocessing module
typedef struct
{
    int width;             // Largeur de l'image (ex: 16 pixels)
    int height;            // Hauteur de l'image (ex: 16 pixels)
    unsigned char *pixels; // Tableau 1D binarisé (0 = fond, 1 = trait)
} CharacterImage;

// Structure representing a dense layer of the MLP
typedef struct
{
    int input_size;       // Number of inputs coming into this layer
    int output_size;      // Number of neurons in this layer
    double *weights;      // 1D array representing a 2D weight matrix [output_size * input_size]
    double *biases;       // Array of biases [output_size]
    double *outputs;      // Output activations of this layer [output_size]
    double *inputs;       // Stored inputs from the forward pass (used for backprop)
    double *grad_weights; // Gradients for weights
    double *grad_biases;  // Gradients for biases
} Layer;

typedef struct
{
    int num_layers; // Number of layers in the network
    Layer *layers;  // Array of layers
} Network;

// Creates and initializes a neural network with given layer sizes
Network *create_network(int num_layers, int *layer_sizes);

// Frees all memory allocated for the network
void free_network(Network *net);

// Performs forward propagation given an input array of pixels
double *forward_propagation(Network *net, const double *inputs);

// Performs backpropagation and updates weights based on the error gradient
void backward_propagation(Network *net, const double *target, double learning_rate);

// Trains the network on a dataset for a given number of epochs
void train(Network *net, double **dataset_inputs, double **dataset_targets, int dataset_size, int epochs, double learning_rate);

// Predicts the output class (character index) directly using the contract structure !
int predict(Network *net, const CharacterImage *img);

// --- File Persistence Functions ---

// Saves the network weights and biases to a file
int save_weights(Network *net, const char *filename);

// Loads the network weights and biases from a file
int load_weights(Network *net, const char *filename);

#endif // NETWORK_H