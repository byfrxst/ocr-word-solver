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

/* Stretch gray levels between robust histogram endpoints. */
void enhance_contrast(SDL_Surface *gray)
{
    if (!gray || SDL_LockSurface(gray) != 0)
        return;
    size_t histogram[256] = {0};
    size_t total = (size_t)gray->w * gray->h;
    for (int y = 0; y < gray->h; y++)
        for (int x = 0; x < gray->w; x++)
        {
            Uint8 r, g, b;
            SDL_GetRGB(*pixel_at(gray, x, y), gray->format, &r, &g, &b);
            histogram[r]++;
        }

    size_t tail = total / 200;
    size_t count = 0;
    int low = 0;
    int high = 255;
    while (low < 255 && count + histogram[low] <= tail)
        count += histogram[low++];
    count = 0;
    while (high > 0 && count + histogram[high] <= tail)
        count += histogram[high--];

    if (high - low >= 8)
    {
        for (int y = 0; y < gray->h; y++)
            for (int x = 0; x < gray->w; x++)
            {
                Uint32 *p = pixel_at(gray, x, y);
                Uint8 r, g, b;
                SDL_GetRGB(*p, gray->format, &r, &g, &b);
                int value = ((int)r - low) * 255 / (high - low);
                if (value < 0)
                    value = 0;
                if (value > 255)
                    value = 255;
                Uint8 v = (Uint8)value;
                *p = SDL_MapRGB(gray->format, v, v, v);
            }
    }
    SDL_UnlockSurface(gray);
}

/* Replace isolated outliers by the median of a 3 x 3 neighborhood.
   Keep pixels supported by neighboring strokes, including thin lines. */
void reduce_noise(SDL_Surface *gray)
{
    if (!gray || gray->w < 3 || gray->h < 3)
        return;
    SDL_Surface *src = SDL_ConvertSurface(gray, gray->format, 0);
    if (!src)
        return;
    if (SDL_LockSurface(src) != 0)
    {
        SDL_FreeSurface(src);
        return;
    }
    if (SDL_LockSurface(gray) != 0)
    {
        SDL_UnlockSurface(src);
        SDL_FreeSurface(src);
        return;
    }
    for (int y = 1; y < gray->h - 1; y++)
        for (int x = 1; x < gray->w - 1; x++)
        {
            Uint8 vals[9];
            int k = 0;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                {
                    Uint8 r, g, b;
                    SDL_GetRGB(*pixel_at(src, x + dx, y + dy),
                               src->format, &r, &g, &b);
                    vals[k++] = r;
                }
            int center = vals[4];
            int support = 0;
            for (int i = 0; i < 9; i++)
                if (i != 4 && abs((int)vals[i] - center) <= 20)
                    support++;
            if (support > 1)
                continue;
            for (int i = 1; i < 9; i++)
            {
                Uint8 v = vals[i];
                int j = i;
                while (j > 0 && vals[j - 1] > v)
                {
                    vals[j] = vals[j - 1];
                    j--;
                }
                vals[j] = v;
            }
            Uint8 median = vals[4];
            if (abs(center - (int)median) >= 20)
                *pixel_at(gray, x, y) = SDL_MapRGB(gray->format,
                                                  median, median, median);
        }
    SDL_UnlockSurface(gray);
    SDL_UnlockSurface(src);
    SDL_FreeSurface(src);
}

/* Convert to grayscale and apply optional cleanup before binarization. */
void prepare_grayscale(SDL_Surface *surface, int clean)
{
    to_grayscale(surface);
    if (clean)
    {
        reduce_noise(surface);
        enhance_contrast(surface);
    }
}

int otsu_threshold(SDL_Surface *gray)
{
    long histogram[256] = {0};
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

/* Score the alignment of ink along horizontal and vertical axes. */
static double projection_score(const SDL_Point *points, int count,
                               int *rows, int *cols, int bins, double angle)
{
    memset(rows, 0, (size_t)bins * sizeof(*rows));
    memset(cols, 0, (size_t)bins * sizeof(*cols));
    double c = cos(angle * PI / 180.0);
    double s = sin(angle * PI / 180.0);
    double center = bins / 2.0;
    for (int i = 0; i < count; i++)
    {
        double x = points[i].x;
        double y = points[i].y;
        int row = (int)lround(y * c - x * s + center);
        int col = (int)lround(x * c + y * s + center);
        if (row >= 0 && row < bins)
            rows[row]++;
        if (col >= 0 && col < bins)
            cols[col]++;
    }
    double score = 0;
    for (int i = 0; i < bins; i++)
        score += (double)rows[i] * rows[i] + (double)cols[i] * cols[i];
    return score;
}

/* Estimate the correction angle in [-30, 30] degrees. */
double detect_rotation_angle(SDL_Surface *surface)
{
    if (!surface)
        return 0.0;
    SDL_Surface *gray = SDL_ConvertSurfaceFormat(surface, PIXEL_FORMAT, 0);
    if (!gray)
        return 0.0;
    to_grayscale(gray);
    to_black_and_white(gray, otsu_threshold(gray));
    BinaryImage *bin = surface_to_binary(gray);
    SDL_FreeSurface(gray);
    if (!bin)
        return 0.0;

    size_t size = (size_t)bin->width * bin->height;
    size_t ink = 0;
    for (size_t i = 0; i < size; i++)
        ink += bin->pixels[i] != 0;
    if (ink < 20)
    {
        free_binary_image(bin);
        return 0.0;
    }
    size_t stride = (ink - 1) / 80000 + 1;
    SDL_Point *points = malloc(80000 * sizeof(*points));
    int bins = (int)ceil(hypot(bin->width, bin->height)) + 6;
    int *rows = calloc((size_t)bins, sizeof(*rows));
    int *cols = calloc((size_t)bins, sizeof(*cols));
    double best = 0.0;
    if (points && rows && cols)
    {
        size_t seen = 0;
        int count = 0;
        for (int y = 0; y < bin->height; y++)
        {
            for (int x = 0; x < bin->width; x++)
            {
                if (bin->pixels[(size_t)y * bin->width + x] &&
                    seen++ % stride == 0)
                {
                    points[count++] = (SDL_Point){x - bin->width / 2,
                                                 y - bin->height / 2};
                }
            }
        }
        double zero = projection_score(points, count, rows, cols, bins, 0);
        double high = zero;
        for (int a = -30; a <= 30; a++)
        {
            double score = projection_score(points, count, rows, cols,
                                            bins, a);
            if (score > high)
            {
                high = score;
                best = a;
            }
        }
        double coarse = best;
        for (int i = -10; i <= 10; i++)
        {
            double a = coarse + i / 10.0;
            if (a < -30 || a > 30)
                continue;
            double score = projection_score(points, count, rows, cols,
                                            bins, a);
            if (score > high)
            {
                high = score;
                best = a;
            }
        }
        /* Avoid rotating an already straight or ambiguous image. */
        if (high < zero * 1.02 || fabs(best) < 0.15)
            best = 0.0;
    }
    free(points);
    free(rows);
    free(cols);
    free_binary_image(bin);
    return best;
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
