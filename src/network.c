#include "network.h"
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <stdio.h>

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
            fprintf(stderr, "Erreur d'allocation mémoire\n");
            free_network(net);
            return NULL;
        }

        // Initialisation classique des poids entre -0.5 et 0.5
        for (int j = 0; j < in_size * out_size; j++)
        {
            net->layers[i].weights[j] = ((double)rand() / RAND_MAX) - 0.5;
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

void backward_propagation(Network *net, const double *target, double learning_rate)
{
    int num_layers = net->num_layers;

    double **deltas = malloc(num_layers * sizeof(double *));
    for (int i = 0; i < num_layers; i++)
    {
        deltas[i] = malloc(net->layers[i].output_size * sizeof(double));
    }

    Layer *output_layer = &net->layers[num_layers - 1];
    for (int j = 0; j < output_layer->output_size; j++)
    {
        double out = output_layer->outputs[j];
        deltas[num_layers - 1][j] = (out - target[j]) * out * (1.0 - out);
    }

    for (int i = num_layers - 2; i >= 0; i--)
    {
        Layer *current = &net->layers[i];
        Layer *next = &net->layers[i + 1];

        for (int j = 0; j < current->output_size; j++)
        {
            double error_sum = 0.0;
            for (int k = 0; k < next->output_size; k++)
            {
                error_sum += next->weights[k * next->input_size + j] * deltas[i + 1][k];
            }
            double out = current->outputs[j];
            deltas[i][j] = error_sum * out * (1.0 - out);
        }
    }

    for (int i = 0; i < num_layers; i++)
    {
        Layer *layer = &net->layers[i];

        for (int j = 0; j < layer->output_size; j++)
        {
            double delta = deltas[i][j];

            layer->biases[j] -= learning_rate * delta;

            for (int k = 0; k < layer->input_size; k++)
            {
                double input_val = layer->inputs[k];
                layer->weights[j * layer->input_size + k] -= learning_rate * delta * input_val;
            }
        }
    }

    for (int i = 0; i < num_layers; i++)
    {
        free(deltas[i]);
    }
    free(deltas);
}

void train(Network *net, double **dataset_inputs, double **dataset_targets, int dataset_size, int epochs, double learning_rate)
{
    for (int epoch = 0; epoch < epochs; epoch++)
    {
        for (int i = 0; i < dataset_size; i++)
        {
            forward_propagation(net, dataset_inputs[i]);
            backward_propagation(net, dataset_targets[i], learning_rate);
        }
    }
}

int predict(Network *net, const CharacterImage *img)
{
    int input_size = img->width * img->height;
    double *inputs = malloc(input_size * sizeof(double));
    if (!inputs)
        return -1;

    for (int i = 0; i < input_size; i++)
    {
        inputs[i] = (double)img->pixels[i];
    }

    double *outputs = forward_propagation(net, inputs);

    int output_size = net->layers[net->num_layers - 1].output_size;
    int best_class = 0;
    double max_val = outputs[0];

    for (int i = 1; i < output_size; i++)
    {
        if (outputs[i] > max_val)
        {
            max_val = outputs[i];
            best_class = i;
        }
    }

    free(inputs);
    return best_class;
}

int save_weights(Network *net, const char *filename)
{
    if (!net || !filename)
        return 0;

    FILE *file = fopen(filename, "wb");
    if (!file)
        return 0;

    fwrite(&net->num_layers, sizeof(int), 1, file);

    for (int i = 0; i < net->num_layers; i++)
    {
        Layer *layer = &net->layers[i];
        fwrite(&layer->input_size, sizeof(int), 1, file);
        fwrite(&layer->output_size, sizeof(int), 1, file);

        int weights_count = layer->input_size * layer->output_size;
        fwrite(layer->weights, sizeof(double), weights_count, file);
        fwrite(layer->biases, sizeof(double), layer->output_size, file);
    }

    fclose(file);
    return 1;
}

int load_weights(Network *net, const char *filename)
{
    if (!net || !filename)
        return 0;

    FILE *file = fopen(filename, "rb");
    if (!file)
        return 0;

    int num_layers;
    if (fread(&num_layers, sizeof(int), 1, file) != 1 || num_layers != net->num_layers)
    {
        fclose(file);
        return 0;
    }

    for (int i = 0; i < net->num_layers; i++)
    {
        Layer *layer = &net->layers[i];
        int in_size, out_size;

        fread(&in_size, sizeof(int), 1, file);
        fread(&out_size, sizeof(int), 1, file);

        if (in_size != layer->input_size || out_size != layer->output_size)
        {
            fclose(file);
            return 0;
        }

        int weights_count = layer->input_size * layer->output_size;
        fread(layer->weights, sizeof(double), weights_count, file);
        fread(layer->biases, sizeof(double), layer->output_size, file);
    }

    fclose(file);
    return 1;
}