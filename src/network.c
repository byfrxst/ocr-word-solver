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
        net->layers[i].deltas = malloc(out_size * sizeof(double));

        if (!net->layers[i].weights || !net->layers[i].biases ||
            !net->layers[i].outputs || !net->layers[i].inputs || !net->layers[i].deltas)
            
        {
            fprintf(stderr, "Erreur d'allocation mémoire\n");
            free_network(net);
            return NULL;
        }

        // Initialisation classique des poids entre -0.5 et 0.5
        for (int j = 0; j < in_size * out_size; j++)
        {
            net->layers[i].weights[j] = ((double)rand() / RAND_MAX) - 0.5;
        }

        for (int j = 0; j < out_size; j++)
        {
            net->layers[i].biases[j] = 0.0;
            net->layers[i].outputs[j] = 0.0;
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
        free(net->layers[i].deltas);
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

   

    Layer *output_layer = &net->layers[num_layers - 1];
    for (int j = 0; j < output_layer->output_size; j++)
    {
        double out = output_layer->outputs[j];
        net->layers[num_layers - 1].deltas[j] = (out - target[j]) * out * (1.0 - out);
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
                error_sum += next->weights[k * next->input_size + j] * next->deltas[k];
            }
            double out = current->outputs[j];
            current->deltas[j] = error_sum * out * (1.0 - out);
        }
    }

    for (int i = 0; i < num_layers; i++)
    {
        Layer *layer = &net->layers[i];

        for (int j = 0; j < layer->output_size; j++)
        {
            double delta = layer->deltas[j];
            layer->biases[j] -= learning_rate * delta;

            for (int k = 0; k < layer->input_size; k++)
            {
                double input_val = layer->inputs[k];
                layer->weights[j * layer->input_size + k] -= learning_rate * delta * input_val;
            }
        }
    }

    return;
}

void train(Network *net, double **dataset_inputs, double **dataset_targets, int dataset_size, int epochs, double learning_rate)
{
    int *indices = malloc(dataset_size * sizeof(int));
    if (!indices)
        return;

    for (int i = 0; i < dataset_size; i++)
        indices[i] = i;

    int output_size = net->layers[net->num_layers - 1].output_size;

    for (int epoch = 0; epoch < epochs; epoch++)
    {
        // Fisher-Yates
        for (int i = dataset_size - 1; i > 0; i--)
        {
            int j = rand() % (i + 1);
            int tmp = indices[i];
            indices[i] = indices[j];
            indices[j] = tmp;
        }

        int correct = 0;

        for (int i = 0; i < dataset_size; i++)
        {
            int idx = indices[i];
            double *outputs = forward_propagation(net, dataset_inputs[idx]);
            backward_propagation(net, dataset_targets[idx], learning_rate);

            // Compte les bonnes réponses pour suivre la progression
            int pred = 0, target = 0;
            for (int k = 1; k < output_size; k++)
            {
                if (outputs[k] > outputs[pred]) pred = k;
                if (dataset_targets[idx][k] > dataset_targets[idx][target]) target = k;
            }
            if (pred == target) correct++;
        }

        if ((epoch + 1) % 50 == 0 || epoch == epochs - 1)
            printf("Epoch %d/%d - Precision : %.2f%%\n", epoch + 1, epochs, (double)correct / dataset_size * 100.0);
    }

    free(indices);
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