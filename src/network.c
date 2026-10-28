#include "network.h"
#include <stdlib.h>
#include <math.h>
#include <time.h>

Network *create_network(int num_layers, int *layer_sizes)
{
    if (num_layers < 2)
        return NULL;

    Network *net = malloc(sizeof(Network));
    if (!net)
        return NULL;

    net->num_layers = num_layers - 1;
    net->layers = malloc(net->num_layers * sizeof(Layer));
    if (!net->layers)
    {
        free(net);
        return NULL;
    }

    srand(time(NULL));

    for (int i = 0; i < net->num_layers; i++)
    {
        int in_size = layer_sizes[i];
        int out_size = layer_sizes[i + 1];

        net->layers[i].input_size = in_size;
        net->layers[i].output_size = out_size;

        net->layers[i].weights = malloc(in_size * out_size * sizeof(double));
        net->layers[i].biases = malloc(out_size * sizeof(double));
        net->layers[i].outputs = malloc(out_size * sizeof(double));
        net->layers[i].inputs = malloc(in_size * sizeof(double));
        net->layers[i].grad_weights = malloc(in_size * out_size * sizeof(double));
        net->layers[i].grad_biases = malloc(out_size * sizeof(double));

        if (!net->layers[i].weights || !net->layers[i].biases ||
            !net->layers[i].outputs || !net->layers[i].inputs ||
            !net->layers[i].grad_weights || !net->layers[i].grad_biases)
        {
            for (int j = 0; j <= i; j++)
            {
                free(net->layers[j].weights);
                free(net->layers[j].biases);
                free(net->layers[j].outputs);
                free(net->layers[j].inputs);
                free(net->layers[j].grad_weights);
                free(net->layers[j].grad_biases);
            }
            free(net->layers);
            free(net);
            return NULL;
        }

        double limit = sqrt(2.0 / in_size);
        for (int j = 0; j < in_size * out_size; j++)
        {
            net->layers[i].weights[j] = ((double)rand() / RAND_MAX) * 2.0 * limit - limit;
            net->layers[i].grad_weights[j] = 0.0;
        }

        for (int j = 0; j < out_size; j++)
        {
            net->layers[i].biases[j] = 0.0;
            net->layers[i].outputs[j] = 0.0;
            net->layers[i].grad_biases[j] = 0.0;
        }

        for (int j = 0; j < in_size; j++)
        {
            net->layers[i].inputs[j] = 0.0;
        }
    }

    return net;
}

void free_network(Network *net)
{
    if (!net)
        return;

    for (int i = 0; i < net->num_layers; i++)
    {
        free(net->layers[i].weights);
        free(net->layers[i].biases);
        free(net->layers[i].outputs);
        free(net->layers[i].inputs);
        free(net->layers[i].grad_weights);
        free(net->layers[i].grad_biases);
    }

    free(net->layers);
    free(net);
}

#include "network.h"
#include <stdlib.h>
#include <math.h>

double *forward_propagation(Network *net, const double *inputs)
{
    double *current_inputs = (double *)inputs;

    for (int i = 0; i < net->num_layers; i++)
    {
        Layer *layer = &net->layers[i];

        for (int j = 0; j < layer->input_size; j++)
        {
            layer->inputs[j] = current_inputs[j];
        }

        for (int j = 0; j < layer->output_size; j++)
        {
            double sum = layer->biases[j];
            for (int k = 0; k < layer->input_size; k++)
            {
                sum += layer->weights[j * layer->input_size + k] * current_inputs[k];
            }
            layer->outputs[j] = 1.0 / (1.0 + exp(-sum));
        }

        current_inputs = layer->outputs;
    }

    return net->layers[net->num_layers - 1].outputs;
}