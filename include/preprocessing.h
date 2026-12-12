#ifndef PREPROCESSING_H
#define PREPROCESSING_H

/*
 * Image loading and preprocessing:
 * loading, grayscale, black and white (Otsu), manual rotation.
 *
 * SDL is only forward-declared here, so the files that include this
 * header without using SDL (like the solver) compile without SDL.
 */

struct SDL_Surface;

/* Binary image: one byte per pixel, 1 = ink (black), 0 = background. */
typedef struct
{
    int width;
    int height;
    unsigned char *pixels; /* row-major: pixels[y * width + x] */
} BinaryImage;

/* Loads an image (png, jpg, bmp...) as a 32-bit surface.
   Transparent pixels are blended over a white background.
   Returns NULL on error. */
struct SDL_Surface *load_image(const char *path);

/* Saves a surface: BMP if the path ends with ".bmp", PNG otherwise.
   Returns 0 on success, -1 on error. */
int save_image(struct SDL_Surface *surface, const char *path);

/* Converts a surface to grayscale (in place). */
void to_grayscale(struct SDL_Surface *surface);

/* Optional grayscale cleanup, in place. */
void enhance_contrast(struct SDL_Surface *gray);
void reduce_noise(struct SDL_Surface *gray);
void prepare_grayscale(struct SDL_Surface *surface, int clean);

/* Computes the Otsu threshold of a grayscale surface.
   Pixels <= threshold are ink, the others are background. */
int otsu_threshold(struct SDL_Surface *gray);

/* Converts a grayscale surface to pure black and white (in place). */
void to_black_and_white(struct SDL_Surface *gray, int threshold);

/* Returns a new surface rotated by angle degrees (counterclockwise
   for a positive angle). The new surface is big enough to hold the
   whole rotated image, empty areas are white. Returns NULL on error. */
struct SDL_Surface *rotate_image(struct SDL_Surface *surface, double angle);

/* Returns the estimated deskew correction in degrees. */
double detect_rotation_angle(struct SDL_Surface *surface);

/* Converts a black and white surface to a BinaryImage. */
BinaryImage *surface_to_binary(struct SDL_Surface *bw);

/* Converts a BinaryImage back to a black and white surface. */
struct SDL_Surface *binary_to_surface(const BinaryImage *img);

void free_binary_image(BinaryImage *img);

#endif /* PREPROCESSING_H */
