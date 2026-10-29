#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>
#include <SDL_image.h>

#include "../include/preprocessing.h"

/* Every surface handled by the image module uses this pixel format. */
#define PIXEL_FORMAT SDL_PIXELFORMAT_ARGB8888

#define PI 3.14159265358979323846

/* Returns a pointer to the pixel (x, y) of a 32-bit surface. */
static Uint32 *pixel_at(SDL_Surface *surface, int x, int y)
{
    Uint8 *row = (Uint8 *)surface->pixels + y * surface->pitch;
    return (Uint32 *)row + x;
}

/* Blends every pixel over a white background, so that transparent
   areas become white instead of black. */
static void remove_transparency(SDL_Surface *surface)
{
    SDL_LockSurface(surface);
    for (int y = 0; y < surface->h; y++)
    {
        for (int x = 0; x < surface->w; x++)
        {
            Uint32 *p = pixel_at(surface, x, y);
            Uint8 r, g, b, a;
            SDL_GetRGBA(*p, surface->format, &r, &g, &b, &a);
            r = (Uint8)((r * a + 255 * (255 - a)) / 255);
            g = (Uint8)((g * a + 255 * (255 - a)) / 255);
            b = (Uint8)((b * a + 255 * (255 - a)) / 255);
            *p = SDL_MapRGBA(surface->format, r, g, b, 255);
        }
    }
    SDL_UnlockSurface(surface);
}

SDL_Surface *load_image(const char *path)
{
    SDL_Surface *raw = IMG_Load(path);
    if (raw == NULL)
    {
        fprintf(stderr, "load_image: %s\n", IMG_GetError());
        return NULL;
    }

    // convert to our 32-bit format so every function can read pixels
    SDL_Surface *surface = SDL_ConvertSurfaceFormat(raw, PIXEL_FORMAT, 0);
    SDL_FreeSurface(raw);
    if (surface == NULL)
    {
        fprintf(stderr, "load_image: %s\n", SDL_GetError());
        return NULL;
    }

    remove_transparency(surface);
    return surface;
}

int save_image(SDL_Surface *surface, const char *path)
{
    size_t len = strlen(path);
    int result;

    if (len >= 4 && strcmp(path + len - 4, ".bmp") == 0)
        result = SDL_SaveBMP(surface, path);
    else
        result = IMG_SavePNG(surface, path);

    if (result != 0)
    {
        fprintf(stderr, "save_image: cannot save %s: %s\n", path,
                SDL_GetError());
        return -1;
    }
    return 0;
}

void to_grayscale(SDL_Surface *surface)
{
    SDL_LockSurface(surface);
    for (int y = 0; y < surface->h; y++)
    {
        for (int x = 0; x < surface->w; x++)
        {
            Uint32 *p = pixel_at(surface, x, y);
            Uint8 r, g, b, a;
            SDL_GetRGBA(*p, surface->format, &r, &g, &b, &a);

            // luminance (ITU-R BT.601 weights), integer arithmetic
            Uint8 gray = (Uint8)((299 * r + 587 * g + 114 * b + 500) / 1000);
            *p = SDL_MapRGBA(surface->format, gray, gray, gray, a);
        }
    }
    SDL_UnlockSurface(surface);
}

int otsu_threshold(SDL_Surface *gray)
{
    long histogram[256] = { 0 };
    long total = (long)gray->w * gray->h;

    // histogram of the gray levels (r = g = b on a grayscale surface)
    SDL_LockSurface(gray);
    for (int y = 0; y < gray->h; y++)
    {
        for (int x = 0; x < gray->w; x++)
        {
            Uint8 r, g, b;
            SDL_GetRGB(*pixel_at(gray, x, y), gray->format, &r, &g, &b);
            histogram[r]++;
        }
    }
    SDL_UnlockSurface(gray);

    double sum_all = 0;
    for (int i = 0; i < 256; i++)
        sum_all += (double)i * histogram[i];

    // try every threshold t, keep the one that maximizes the variance
    // between the two classes [0, t] (ink) and ]t, 255] (background)
    double sum_dark = 0;
    long count_dark = 0;
    double best_variance = -1;
    int threshold = 127;

    for (int t = 0; t < 256; t++)
    {
        count_dark += histogram[t];
        if (count_dark == 0)
            continue;
        long count_light = total - count_dark;
        if (count_light == 0)
            break;

        sum_dark += (double)t * histogram[t];
        double mean_dark = sum_dark / count_dark;
        double mean_light = (sum_all - sum_dark) / count_light;
        double diff = mean_dark - mean_light;
        double variance = (double)count_dark * count_light * diff * diff;

        if (variance > best_variance)
        {
            best_variance = variance;
            threshold = t;
        }
    }
    return threshold;
}

void to_black_and_white(SDL_Surface *gray, int threshold)
{
    SDL_LockSurface(gray);
    for (int y = 0; y < gray->h; y++)
    {
        for (int x = 0; x < gray->w; x++)
        {
            Uint32 *p = pixel_at(gray, x, y);
            Uint8 r, g, b;
            SDL_GetRGB(*p, gray->format, &r, &g, &b);
            Uint8 value = r <= threshold ? 0 : 255;
            *p = SDL_MapRGBA(gray->format, value, value, value, 255);
        }
    }
    SDL_UnlockSurface(gray);
}

/* Reads the color of the pixel (x, y), white if outside the image. */
static void get_color(SDL_Surface *s, int x, int y, double color[3])
{
    if (x < 0 || y < 0 || x >= s->w || y >= s->h)
    {
        color[0] = color[1] = color[2] = 255;
        return;
    }
    Uint8 r, g, b;
    SDL_GetRGB(*pixel_at(s, x, y), s->format, &r, &g, &b);
    color[0] = r;
    color[1] = g;
    color[2] = b;
}

SDL_Surface *rotate_image(SDL_Surface *src, double angle)
{
    double rad = angle * PI / 180.0;
    double c = cos(rad);
    double s = sin(rad);

    // size of the bounding box of the rotated image
    // (the small epsilon avoids an extra pixel for 90, 180...)
    int w = src->w;
    int h = src->h;
    int new_w = (int)ceil(fabs(w * c) + fabs(h * s) - 1e-6);
    int new_h = (int)ceil(fabs(w * s) + fabs(h * c) - 1e-6);

    SDL_Surface *dst =
        SDL_CreateRGBSurfaceWithFormat(0, new_w, new_h, 32, PIXEL_FORMAT);
    if (dst == NULL)
    {
        fprintf(stderr, "rotate_image: %s\n", SDL_GetError());
        return NULL;
    }

    SDL_LockSurface(src);
    SDL_LockSurface(dst);

    // for every destination pixel, find where it comes from in the
    // source image (inverse rotation around the centers), then mix
    // the 4 nearest source pixels (bilinear interpolation)
    for (int y = 0; y < new_h; y++)
    {
        for (int x = 0; x < new_w; x++)
        {
            double dx = x + 0.5 - new_w / 2.0;
            double dy = y + 0.5 - new_h / 2.0;
            double sx = dx * c - dy * s + w / 2.0 - 0.5;
            double sy = dx * s + dy * c + h / 2.0 - 0.5;

            int x0 = (int)floor(sx);
            int y0 = (int)floor(sy);
            double fx = sx - x0;
            double fy = sy - y0;

            double c00[3], c10[3], c01[3], c11[3];
            get_color(src, x0, y0, c00);
            get_color(src, x0 + 1, y0, c10);
            get_color(src, x0, y0 + 1, c01);
            get_color(src, x0 + 1, y0 + 1, c11);

            Uint8 out[3];
            for (int i = 0; i < 3; i++)
            {
                double top = c00[i] * (1 - fx) + c10[i] * fx;
                double bottom = c01[i] * (1 - fx) + c11[i] * fx;
                out[i] = (Uint8)(top * (1 - fy) + bottom * fy + 0.5);
            }
            *pixel_at(dst, x, y) =
                SDL_MapRGBA(dst->format, out[0], out[1], out[2], 255);
        }
    }

    SDL_UnlockSurface(dst);
    SDL_UnlockSurface(src);
    return dst;
}

BinaryImage *surface_to_binary(SDL_Surface *bw)
{
    BinaryImage *img = malloc(sizeof(BinaryImage));
    if (img == NULL)
        return NULL;
    img->width = bw->w;
    img->height = bw->h;
    img->pixels = malloc((size_t)bw->w * bw->h);
    if (img->pixels == NULL)
    {
        free(img);
        return NULL;
    }

    SDL_LockSurface(bw);
    for (int y = 0; y < bw->h; y++)
    {
        for (int x = 0; x < bw->w; x++)
        {
            Uint8 r, g, b;
            SDL_GetRGB(*pixel_at(bw, x, y), bw->format, &r, &g, &b);
            img->pixels[y * bw->w + x] = r < 128 ? 1 : 0;
        }
    }
    SDL_UnlockSurface(bw);
    return img;
}

SDL_Surface *binary_to_surface(const BinaryImage *img)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, img->width,
                                                    img->height, 32,
                                                    PIXEL_FORMAT);
    if (s == NULL)
        return NULL;

    Uint32 black = SDL_MapRGBA(s->format, 0, 0, 0, 255);
    Uint32 white = SDL_MapRGBA(s->format, 255, 255, 255, 255);

    SDL_LockSurface(s);
    for (int y = 0; y < img->height; y++)
        for (int x = 0; x < img->width; x++)
            *pixel_at(s, x, y) =
                img->pixels[y * img->width + x] ? black : white;
    SDL_UnlockSurface(s);
    return s;
}

void free_binary_image(BinaryImage *img)
{
    if (img == NULL)
        return;
    free(img->pixels);
    free(img);
}
