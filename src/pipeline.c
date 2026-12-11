#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>

#include "../include/pipeline.h"

//convert neural network output class index to uppercase ASCII character
char class_to_char(Network *net, int cls)
{
    if (net == NULL || cls < 0 || net->num_layers <= 0)
    {
        return '?';
    }

    int out_size = net->layers[net->num_layers - 1].output_size;
    if (out_size == 26 && cls < 26)
    {
        return (char)('A' + cls);
    }
    if (out_size == 5 && cls < 5)
    {
        char vowels[5] = {'A', 'E', 'I', 'O', 'U'};
        return vowels[cls];
    }

    return '?';
}

//extract one box from binary image, predict its char, and free temp image
char recognize_box(BinaryImage *binary, Box box, Network *net)
{
    if (box.w <= 0 || box.h <= 0)
    {
        return ' ';
    }

    CharacterImage *ch = extract_character(binary, box);
    if (ch == NULL)
    {
        return '?';
    }

    int cls = predict(net, ch);
    free_character(ch);

    return class_to_char(net, cls);
}

//allocate and fill SolvedData from segmented layout and neural network
SolvedData *build_solved_data(BinaryImage *binary,
                                     Layout *layout, Network *net)
{
    SolvedData *data = calloc(1, sizeof(SolvedData));
    if (data == NULL)
    {
        return NULL;
    }

    data->grid_rows = layout->rows;
    data->grid_cols = layout->cols;
    data->word_count = layout->word_count;

    data->grid = calloc((size_t)layout->rows, sizeof(char *));
    if (data->grid == NULL)
    {
        free(data);
        return NULL;
    }

    for (int r = 0; r < layout->rows; r++)
    {
        data->grid[r] = calloc((size_t)(layout->cols + 1), sizeof(char));
        if (data->grid[r] == NULL)
        {
            free_solved_data(data);
            return NULL;
        }

        for (int c = 0; c < layout->cols; c++)
        {
            Box cell_letter = layout->grid_letters[r * layout->cols + c];
            data->grid[r][c] = recognize_box(binary, cell_letter, net);
        }
        data->grid[r][layout->cols] = '\0';
    }

    if (layout->word_count > 0)
    {
        data->words = calloc((size_t)layout->word_count, sizeof(char *));
        if (data->words == NULL)
        {
            free_solved_data(data);
            return NULL;
        }

        for (int w = 0; w < layout->word_count; w++)
        {
            const WordBox *wb = &layout->words[w];
            data->words[w] = calloc((size_t)(wb->letter_count + 1),
                                    sizeof(char));
            if (data->words[w] == NULL)
            {
                free_solved_data(data);
                return NULL;
            }

            for (int l = 0; l < wb->letter_count; l++)
            {
                data->words[w][l] = recognize_box(binary, wb->letters[l], net);
            }
            data->words[w][wb->letter_count] = '\0';
        }
    }

    return data;
}

Layout *pipeline_detect_from_surface(SDL_Surface *src_surface,
                                    BinaryImage **out_binary)
{
    if (src_surface == NULL)
    {
        return NULL;
    }

    //work on a copy to preserve original colored surface
    SDL_Surface *bw = SDL_ConvertSurface(src_surface, src_surface->format, 0);
    if (bw == NULL)
    {
        return NULL;
    }

    to_grayscale(bw);
    int threshold = otsu_threshold(bw);
    to_black_and_white(bw, threshold);

    BinaryImage *binary = surface_to_binary(bw);
    SDL_FreeSurface(bw);
    if (binary == NULL)
    {
        return NULL;
    }

    Layout *layout = detect_layout(binary);
    if (layout == NULL)
    {
        free_binary_image(binary);
        return NULL;
    }

    if (out_binary != NULL)
    {
        *out_binary = binary;
    }
    else
    {
        free_binary_image(binary);
    }

    return layout;
}

PipelineResult *pipeline_solve_layout(BinaryImage *binary,
                                      Layout *layout, Network *net)
{
    if (binary == NULL || layout == NULL || net == NULL)
    {
        return NULL;
    }

    PipelineResult *res = calloc(1, sizeof(PipelineResult));
    if (res == NULL)
    {
        return NULL;
    }

    res->layout = layout;
    res->data = build_solved_data(binary, layout, net);
    if (res->data == NULL)
    {
        free(res);
        return NULL;
    }

    res->result_count = res->data->word_count;
    if (res->result_count > 0)
    {
        res->results = calloc((size_t)res->result_count, sizeof(WordResult));
        if (res->results == NULL)
        {
            free_solved_data(res->data);
            free(res);
            return NULL;
        }

        for (int i = 0; i < res->result_count; i++)
        {
            WordResult *wr = &res->results[i];
            wr->found = find_word(res->data, res->data->words[i],
                                  &wr->x0, &wr->y0, &wr->x1, &wr->y1);
        }
    }

    return res;
}

PipelineResult *pipeline_run(SDL_Surface *src_surface, Network *net)
{
    if (src_surface == NULL || net == NULL)
    {
        return NULL;
    }

    BinaryImage *binary = NULL;
    Layout *layout = pipeline_detect_from_surface(src_surface, &binary);
    if (layout == NULL)
    {
        return NULL;
    }

    PipelineResult *res = pipeline_solve_layout(binary, layout, net);
    free_binary_image(binary);

    if (res == NULL)
    {
        free_layout(layout);
        return NULL;
    }

    return res;
}

void free_pipeline_result(PipelineResult *res)
{
    if (res == NULL)
    {
        return;
    }

    free_layout(res->layout);
    free_solved_data(res->data);
    free(res->results);
    free(res);
    return;
}