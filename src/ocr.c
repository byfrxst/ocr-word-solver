/*
 * ocr: demonstration program of the image part (first defense).
 *
 *   ./ocr grayscale <image> <output>
 *   ./ocr binarize  <image> <output>
 *   ./ocr rotate    <image> <angle> <output>
 *   ./ocr detect    <image> <output_dir>
 *   ./ocr all       <image> <output_dir> [angle]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include "../include/preprocessing.h"
#include "../include/segmentation.h"

#define PATH_SIZE 1024

static void print_usage(const char *name)
{
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s grayscale <image> <output>\n", name);
    fprintf(stderr, "  %s binarize <image> <output>\n", name);
    fprintf(stderr, "  %s clean <image> <output>\n", name);
    fprintf(stderr, "  %s rotate <image> <angle> <output>\n", name);
    fprintf(stderr, "  %s detect <image> <output_dir>\n", name);
    fprintf(stderr, "  %s all <image> <output_dir> [angle]\n", name);
    fprintf(stderr, "The angle is in degrees, counterclockwise.\n");
}

/* Reads an angle in degrees. Returns 0 on success, -1 otherwise. */
static int parse_angle(const char *text, double *angle)
{
    char *end;
    *angle = strtod(text, &end);
    if (end == text || *end != '\0')
    {
        fprintf(stderr, "Error: invalid angle '%s'\n", text);
        return -1;
    }
    return 0;
}

/* Saves a surface and prints its path. Returns 0 on success. */
static int save_step(SDL_Surface *s, const char *dir, const char *name)
{
    char path[PATH_SIZE * 2];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    if (save_image(s, path) != 0)
        return -1;
    printf("Saved %s\n", path);
    return 0;
}

static int command_grayscale(const char *input, const char *output)
{
    SDL_Surface *image = load_image(input);
    if (image == NULL)
        return 1;
    to_grayscale(image);
    int result = save_image(image, output);
    SDL_FreeSurface(image);
    return result == 0 ? 0 : 1;
}

static int command_clean(const char *input, const char *output)
{
    SDL_Surface *image = load_image(input);
    if (image == NULL)
        return 1;
    prepare_grayscale(image, 1);
    int result = save_image(image, output);
    SDL_FreeSurface(image);
    return result == 0 ? 0 : 1;
}

static int command_binarize(const char *input, const char *output)
{
    SDL_Surface *image = load_image(input);
    if (image == NULL)
        return 1;
    to_grayscale(image);
    int threshold = otsu_threshold(image);
    printf("Otsu threshold: %d\n", threshold);
    to_black_and_white(image, threshold);
    int result = save_image(image, output);
    SDL_FreeSurface(image);
    return result == 0 ? 0 : 1;
}

static int command_rotate(const char *input, const char *angle_text,
                          const char *output)
{
    double angle;
    if (parse_angle(angle_text, &angle) != 0)
        return 1;
    SDL_Surface *image = load_image(input);
    if (image == NULL)
        return 1;
    SDL_Surface *rotated = rotate_image(image, angle);
    SDL_FreeSurface(image);
    if (rotated == NULL)
        return 1;
    int result = save_image(rotated, output);
    SDL_FreeSurface(rotated);
    return result == 0 ? 0 : 1;
}

/* Full chain: [rotation], grayscale, black and white, detection,
   cutting. When steps != 0, every intermediate image is saved. */
static int run_chain(const char *input, const char *dir, int rotate,
                     double angle, int steps)
{
    if (make_directory(dir) != 0)
        return 1;

    SDL_Surface *image = load_image(input);
    if (image == NULL)
        return 1;

    if (rotate)
    {
        SDL_Surface *rotated = rotate_image(image, angle);
        SDL_FreeSurface(image);
        if (rotated == NULL)
            return 1;
        image = rotated;
        if (steps)
            save_step(image, dir, "step1_rotated.png");
    }

    // work on a copy: the original colors are kept for the drawing
    SDL_Surface *bw = SDL_ConvertSurface(image, image->format, 0);
    if (bw == NULL)
    {
        SDL_FreeSurface(image);
        return 1;
    }
    to_grayscale(bw);
    if (steps)
        save_step(bw, dir, "step2_grayscale.png");

    int threshold = otsu_threshold(bw);
    to_black_and_white(bw, threshold);
    printf("Otsu threshold: %d\n", threshold);
    if (steps)
        save_step(bw, dir, "step3_black_and_white.png");

    BinaryImage *binary = surface_to_binary(bw);
    SDL_FreeSurface(bw);
    if (binary == NULL)
    {
        SDL_FreeSurface(image);
        return 1;
    }

    int status = 1;
    Layout *layout = detect_layout(binary);
    if (layout != NULL)
    {
        print_layout(layout);

        SDL_Surface *drawing = draw_layout(image, layout);
        if (drawing != NULL)
        {
            save_step(drawing, dir, "step4_detection.png");
            SDL_FreeSurface(drawing);
        }

        int saved = save_letters(binary, layout, dir);
        if (saved >= 0)
        {
            printf("Saved %d letter images in %s/grid and %s/words\n",
                   saved, dir, dir);
            status = 0;
        }

        // show what the neural network will receive for the first cell
        CharacterImage *first =
            extract_character(binary, layout->grid_letters[0]);
        if (first != NULL)
        {
            printf("Normalized letter of the cell (0, 0), %d x %d:\n",
                   first->width, first->height);
            print_character(first);
            free_character(first);
        }
        free_layout(layout);
    }

    free_binary_image(binary);
    SDL_FreeSurface(image);
    return status;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        print_usage(argv[0]);
        return 1;
    }

    const char *command = argv[1];
    int status;

    if (strcmp(command, "grayscale") == 0 && argc == 4)
        status = command_grayscale(argv[2], argv[3]);
    else if (strcmp(command, "clean") == 0 && argc == 4)
        status = command_clean(argv[2], argv[3]);
    else if (strcmp(command, "binarize") == 0 && argc == 4)
        status = command_binarize(argv[2], argv[3]);
    else if (strcmp(command, "rotate") == 0 && argc == 5)
        status = command_rotate(argv[2], argv[3], argv[4]);
    else if (strcmp(command, "detect") == 0 && argc == 4)
        status = run_chain(argv[2], argv[3], 0, 0, 0);
    else if (strcmp(command, "all") == 0 && (argc == 4 || argc == 5))
    {
        double angle = 0;
        if (argc == 5 && parse_angle(argv[4], &angle) != 0)
            return 1;
        status = run_chain(argv[2], argv[3], argc == 5, angle, 1);
    }
    else
    {
        print_usage(argv[0]);
        return 1;
    }

    IMG_Quit();
    SDL_Quit();
    return status;
}
