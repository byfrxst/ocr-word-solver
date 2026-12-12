#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <SDL.h>
#include <SDL_image.h>

#include "../include/segmentation.h"

/* Connected components with fewer pixels are ignored (noise). */
#define MIN_COMPONENT_PIXELS 4

/* A column (or row) of the grid is a line if the grid component
   covers at least 60% of it. */
#define LINE_RATIO_NUM 6
#define LINE_RATIO_DEN 10

/* The subject guarantees at least 5 rows and 5 columns. */
#define MIN_GRID_SIZE 5

/* White margin added around the saved letter images. */
#define LETTER_PADDING 2

/* Maximum length of the paths of the saved images. */
#define PATH_SIZE 1024

/* A connected component: a group of touching ink pixels. */
typedef struct
{
    int min_x;
    int min_y;
    int max_x;
    int max_y;
    int count; /* number of pixels */
} Component;

/* Result of the connected component labeling. */
typedef struct
{
    int *labels;      /* component of each pixel, -1 for background */
    Component *comps; /* array of the components */
    int count;        /* number of components */
} Labeling;

/* ------------------------------------------------------------------ */
/*                           Small helpers                            */
/* ------------------------------------------------------------------ */

static int min_int(int a, int b)
{
    return a < b ? a : b;
}

static int max_int(int a, int b)
{
    return a > b ? a : b;
}

static Box component_box(const Component *c)
{
    Box box = { c->min_x, c->min_y, c->max_x - c->min_x + 1,
                c->max_y - c->min_y + 1 };
    return box;
}

/* Smallest box containing a and b (a box with w == 0 is empty). */
static Box box_union(Box a, Box b)
{
    if (a.w == 0)
        return b;
    if (b.w == 0)
        return a;
    int x0 = min_int(a.x, b.x);
    int y0 = min_int(a.y, b.y);
    int x1 = max_int(a.x + a.w, b.x + b.w);
    int y1 = max_int(a.y + a.h, b.y + b.h);
    Box box = { x0, y0, x1 - x0, y1 - y0 };
    return box;
}

static Box grow_box(Box b, int margin)
{
    Box box = { b.x - margin, b.y - margin, b.w + 2 * margin,
                b.h + 2 * margin };
    return box;
}

static int box_contains(Box b, int x, int y)
{
    return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

static int compare_box_y(const void *a, const void *b)
{
    const Box *ba = a;
    const Box *bb = b;
    if (ba->y != bb->y)
        return ba->y - bb->y;
    return ba->x - bb->x;
}

static int compare_box_x(const void *a, const void *b)
{
    const Box *ba = a;
    const Box *bb = b;
    return ba->x - bb->x;
}

static int compare_int(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

/* ------------------------------------------------------------------ */
/*                    Connected component labeling                    */
/* ------------------------------------------------------------------ */

static void free_labeling(Labeling *lab)
{
    free(lab->labels);
    free(lab->comps);
}

/* Gives a number to every group of touching ink pixels
   (8-connectivity). Uses an explicit stack instead of recursion,
   so big components cannot overflow the call stack.
   Returns 0 on success, -1 if out of memory. */
static int label_components(const BinaryImage *img, Labeling *lab)
{
    int w = img->width;
    int h = img->height;
    int size = w * h;
    int capacity = 64;

    lab->count = 0;
    lab->labels = malloc((size_t)size * sizeof(int));
    lab->comps = malloc((size_t)capacity * sizeof(Component));
    int *stack = malloc((size_t)size * sizeof(int));
    if (lab->labels == NULL || lab->comps == NULL || stack == NULL)
    {
        free(stack);
        free_labeling(lab);
        return -1;
    }

    for (int i = 0; i < size; i++)
        lab->labels[i] = -1;

    for (int start = 0; start < size; start++)
    {
        if (!img->pixels[start] || lab->labels[start] != -1)
            continue;

        if (lab->count == capacity)
        {
            capacity *= 2;
            Component *bigger =
                realloc(lab->comps, (size_t)capacity * sizeof(Component));
            if (bigger == NULL)
            {
                free(stack);
                free_labeling(lab);
                return -1;
            }
            lab->comps = bigger;
        }

        // new component: flood fill from this pixel
        int id = lab->count++;
        Component *c = &lab->comps[id];
        c->min_x = c->max_x = start % w;
        c->min_y = c->max_y = start / w;
        c->count = 0;

        int top = 0;
        stack[top++] = start;
        lab->labels[start] = id;

        while (top > 0)
        {
            int p = stack[--top];
            int px = p % w;
            int py = p / w;

            c->count++;
            c->min_x = min_int(c->min_x, px);
            c->max_x = max_int(c->max_x, px);
            c->min_y = min_int(c->min_y, py);
            c->max_y = max_int(c->max_y, py);

            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    int nx = px + dx;
                    int ny = py + dy;
                    if (nx < 0 || ny < 0 || nx >= w || ny >= h)
                        continue;
                    int n = ny * w + nx;
                    if (img->pixels[n] && lab->labels[n] == -1)
                    {
                        lab->labels[n] = id;
                        stack[top++] = n;
                    }
                }
            }
        }
    }

    free(stack);
    return 0;
}

/* ------------------------------------------------------------------ */
/*                           Grid detection                           */
/* ------------------------------------------------------------------ */

/* Finds the lines of the grid inside its bounding box b: the columns
   (vertical != 0) or rows mostly covered by the grid component.
   Neighbouring line pixels (thick lines) are merged, and the middle
   of each line is stored in positions (size: length of b + 1).
   Returns the number of lines. */
static int find_lines(const Labeling *lab, int width, int grid_id, Box b,
                      int vertical, int *positions)
{
    int length = vertical ? b.w : b.h; // number of candidate lines
    int span = vertical ? b.h : b.w;   // length of a candidate line
    int origin = vertical ? b.x : b.y;
    int count = 0;
    int run_start = -1;

    for (int i = 0; i <= length; i++)
    {
        int is_line = 0;
        if (i < length)
        {
            int covered = 0;
            for (int j = 0; j < span; j++)
            {
                int x = vertical ? b.x + i : b.x + j;
                int y = vertical ? b.y + j : b.y + i;
                if (lab->labels[y * width + x] == grid_id)
                    covered++;
            }
            is_line = covered * LINE_RATIO_DEN >= span * LINE_RATIO_NUM;
        }

        if (is_line && run_start < 0)
            run_start = i;
        else if (!is_line && run_start >= 0)
        {
            positions[count++] = origin + (run_start + i - 1) / 2;
            run_start = -1;
        }
    }
    return count;
}

/* Returns i such that lines[i] <= v < lines[i + 1], or -1. */
static int find_interval(const int *lines, int count, int v)
{
    for (int i = 0; i + 1 < count; i++)
        if (lines[i] <= v && v < lines[i + 1])
            return i;
    return -1;
}

/* ------------------------------------------------------------------ */
/*                         Word list detection                        */
/* ------------------------------------------------------------------ */

/* Growing array of boxes. */
typedef struct
{
    Box *items;
    int count;
    int capacity;
} BoxList;

/* Adds a box at the end of the list. Returns 0, or -1 if no memory. */
static int box_list_push(BoxList *list, Box b)
{
    if (list->count == list->capacity)
    {
        int new_capacity = list->capacity == 0 ? 64 : list->capacity * 2;
        Box *bigger =
            realloc(list->items, (size_t)new_capacity * sizeof(Box));
        if (bigger == NULL)
            return -1;
        list->items = bigger;
        list->capacity = new_capacity;
    }
    list->items[list->count++] = b;
    return 0;
}

/* Shrinks a box to the ink it contains (w == 0 if no ink). */
static Box tight_box(const BinaryImage *img, Box b)
{
    Box result = { 0, 0, 0, 0 };
    for (int y = b.y; y < b.y + b.h; y++)
    {
        for (int x = b.x; x < b.x + b.w; x++)
        {
            if (img->pixels[y * img->width + x])
            {
                Box pixel = { x, y, 1, 1 };
                result = box_union(result, pixel);
            }
        }
    }
    return result;
}

/* Letters that touch each other (tight fonts) form one component,
   much wider than a letter. Such a box is cut at its weakest column
   (the one with the least ink) in its central half, again and again
   while the pieces are still too wide. The letters are added to list.
   Returns 0 on success, -1 if out of memory. */
static int split_wide_box(const BinaryImage *img, Box b, BoxList *list,
                          int depth)
{
    // widest real letter (W) is about 1.2 times wider than high
    if (depth < 8 && b.w * 10 > b.h * 13)
    {
        int best = -1;
        int best_ink = b.h + 1;
        for (int i = b.w / 4; i < b.w - b.w / 4; i++)
        {
            int ink = 0;
            for (int y = b.y; y < b.y + b.h; y++)
                ink += img->pixels[y * img->width + b.x + i];
            int closer = best < 0
                         || abs(i - b.w / 2) < abs(best - b.w / 2);
            if (ink < best_ink || (ink == best_ink && closer))
            {
                best_ink = ink;
                best = i;
            }
        }

        // only cut at a thin junction (less than 30% of the height)
        if (best > 0 && best_ink * 10 <= b.h * 3)
        {
            Box left = { b.x, b.y, best, b.h };
            Box right = { b.x + best + 1, b.y, b.w - best - 1, b.h };
            left = tight_box(img, left);
            right = tight_box(img, right);
            if (left.w > 0 && right.w > 0)
            {
                if (split_wide_box(img, left, list, depth + 1) != 0)
                    return -1;
                return split_wide_box(img, right, list, depth + 1);
            }
        }
    }
    return box_list_push(list, b);
}

/* Adds a word made of n letters (sorted left to right) to the layout.
   Returns 0 on success, -1 if out of memory. */
static int add_word(Layout *layout, int *capacity, const Box *letters,
                    int n)
{
    if (layout->word_count == *capacity)
    {
        int new_capacity = *capacity == 0 ? 16 : *capacity * 2;
        WordBox *bigger = realloc(layout->words,
                                  (size_t)new_capacity * sizeof(WordBox));
        if (bigger == NULL)
            return -1;
        layout->words = bigger;
        *capacity = new_capacity;
    }

    WordBox *word = &layout->words[layout->word_count];
    word->letters = malloc((size_t)n * sizeof(Box));
    if (word->letters == NULL)
        return -1;
    word->letter_count = n;
    word->box.w = 0;
    for (int i = 0; i < n; i++)
    {
        word->letters[i] = letters[i];
        word->box = box_union(word->box, letters[i]);
    }
    layout->word_count++;
    return 0;
}

/* Cuts one line of text into letters, then into words.
   Returns 0 on success, -1 if out of memory. */
static int add_line_words(Layout *layout, int *capacity, Box *line, int n)
{
    qsort(line, (size_t)n, sizeof(Box), compare_box_x);

    // merge the pieces that are mostly one above the other:
    // they belong to the same letter (broken letter)
    int letters = 0;
    for (int i = 0; i < n; i++)
    {
        if (letters > 0)
        {
            Box prev = line[letters - 1];
            int overlap = min_int(prev.x + prev.w, line[i].x + line[i].w)
                          - line[i].x;
            if (overlap * 2 >= min_int(prev.w, line[i].w))
            {
                line[letters - 1] = box_union(prev, line[i]);
                continue;
            }
        }
        line[letters++] = line[i];
    }

    int height = 0;
    for (int i = 0; i < letters; i++)
        height = max_int(height, line[i].h);

    // a gap wider than a letter height separates two words
    int start = 0;
    for (int i = 1; i <= letters; i++)
    {
        int end_of_word = i == letters;
        if (!end_of_word)
        {
            int gap = line[i].x - (line[i - 1].x + line[i - 1].w);
            end_of_word = gap > height;
        }
        if (end_of_word)
        {
            if (add_word(layout, capacity, line + start, i - start) != 0)
                return -1;
            start = i;
        }
    }
    return 0;
}

/* Groups the letters into lines of text, then into words.
   Returns 0 on success, -1 if out of memory. */
static int group_words(Layout *layout, Box *boxes, int n)
{
    int capacity = 0;

    // group the letters into lines of text, from top to bottom:
    // a letter belongs to the current line if it overlaps it
    // vertically by at least half of its height
    qsort(boxes, (size_t)n, sizeof(Box), compare_box_y);
    int line_start = 0;
    int line_top = boxes[0].y;
    int line_bottom = boxes[0].y + boxes[0].h;

    for (int i = 1; i <= n; i++)
    {
        int same_line = 0;
        if (i < n)
        {
            int top = max_int(line_top, boxes[i].y);
            int bottom = min_int(line_bottom, boxes[i].y + boxes[i].h);
            int smallest = min_int(line_bottom - line_top, boxes[i].h);
            same_line = (bottom - top) * 2 >= smallest;
        }

        if (same_line)
        {
            line_top = min_int(line_top, boxes[i].y);
            line_bottom = max_int(line_bottom, boxes[i].y + boxes[i].h);
            continue;
        }

        if (add_line_words(layout, &capacity, boxes + line_start,
                           i - line_start)
            != 0)
            return -1;

        if (i < n)
        {
            line_start = i;
            line_top = boxes[i].y;
            line_bottom = boxes[i].y + boxes[i].h;
        }
    }

    layout->list.w = 0;
    for (int i = 0; i < layout->word_count; i++)
        layout->list = box_union(layout->list, layout->words[i].box);
    return 0;
}

/* Builds the word list from the components found outside the grid.
   Returns 0 on success, -1 if out of memory. */
static int find_words(const BinaryImage *img, Layout *layout, Box *boxes,
                      int n)
{
    if (n == 0)
        return 0;

    // Use the grid scale to reject specks before estimating text height.
    int min_height = max_int(2, layout->grid.h / layout->rows / 4);
    int *heights = malloc((size_t)n * sizeof(int));
    if (heights == NULL)
        return -1;
    int count = 0;
    for (int i = 0; i < n; i++)
        if (boxes[i].h >= min_height)
            heights[count++] = boxes[i].h;
    if (count == 0)
    {
        free(heights);
        return 0;
    }
    qsort(heights, (size_t)count, sizeof(int), compare_int);
    int median = heights[count / 2];
    free(heights);

    // keep the real letters, and cut the ones that touch each other
    BoxList letters = { NULL, 0, 0 };
    for (int i = 0; i < n; i++)
    {
        if (boxes[i].h < min_height || boxes[i].h * 2 < median)
            continue;
        if (split_wide_box(img, boxes[i], &letters, 0) != 0)
        {
            free(letters.items);
            return -1;
        }
    }

    int result = 0;
    if (letters.count > 0)
        result = group_words(layout, letters.items, letters.count);
    free(letters.items);
    return result;
}

/* ------------------------------------------------------------------ */
/*                          Main detection                            */
/* ------------------------------------------------------------------ */

/* Fills the cells of the grid from the positions of its lines. */
static void fill_cells(Layout *layout, const int *vlines, const int *hlines)
{
    for (int r = 0; r < layout->rows; r++)
    {
        for (int c = 0; c < layout->cols; c++)
        {
            Box cell = { vlines[c], hlines[r], vlines[c + 1] - vlines[c],
                         hlines[r + 1] - hlines[r] };
            layout->cells[r * layout->cols + c] = cell;
        }
    }
}

/* Sorts the components: letters of the grid go to their cell, the
   others (outside the grid) go to outside[]. Returns their number. */
static int sort_components(Layout *layout, const Labeling *lab,
                           int grid_id, const int *vlines,
                           const int *hlines, Box *outside)
{
    int outside_count = 0;
    for (int i = 0; i < lab->count; i++)
    {
        if (i == grid_id || lab->comps[i].count < MIN_COMPONENT_PIXELS)
            continue;

        Box b = component_box(&lab->comps[i]);
        int cx = b.x + b.w / 2;
        int cy = b.y + b.h / 2;
        int col = find_interval(vlines, layout->cols + 1, cx);
        int row = find_interval(hlines, layout->rows + 1, cy);

        if (row >= 0 && col >= 0)
        {
            // inside a cell: part of its letter, unless it is tiny
            int index = row * layout->cols + col;
            if (b.h * 5 >= layout->cells[index].h)
                layout->grid_letters[index] =
                    box_union(layout->grid_letters[index], b);
        }
        else if (!box_contains(layout->grid, cx, cy))
            outside[outside_count++] = b;
    }
    return outside_count;
}

static Layout *build_layout(const BinaryImage *img, const Labeling *lab)
{
    // the grid is the component with the biggest bounding box:
    // all its borders touch each other, so they form one component
    int grid_id = -1;
    long best_area = 0;
    for (int i = 0; i < lab->count; i++)
    {
        Box b = component_box(&lab->comps[i]);
        long area = (long)b.w * b.h;
        if (area > best_area)
        {
            best_area = area;
            grid_id = i;
        }
    }
    if (grid_id < 0)
    {
        fprintf(stderr, "detect_layout: the image is empty\n");
        return NULL;
    }

    Box grid = component_box(&lab->comps[grid_id]);
    int *vlines = malloc((size_t)(grid.w + 1) * sizeof(int));
    int *hlines = malloc((size_t)(grid.h + 1) * sizeof(int));
    Box *outside = malloc((size_t)lab->count * sizeof(Box));
    Layout *layout = calloc(1, sizeof(Layout));
    if (vlines == NULL || hlines == NULL || outside == NULL
        || layout == NULL)
        goto error;

    int nv = find_lines(lab, img->width, grid_id, grid, 1, vlines);
    int nh = find_lines(lab, img->width, grid_id, grid, 0, hlines);
    if (nv < MIN_GRID_SIZE + 1 || nh < MIN_GRID_SIZE + 1)
    {
        fprintf(stderr, "detect_layout: no grid found (%d x %d lines)\n",
                nh, nv);
        goto error;
    }

    layout->grid = grid;
    layout->rows = nh - 1;
    layout->cols = nv - 1;
    size_t cell_count = (size_t)layout->rows * layout->cols;
    layout->cells = malloc(cell_count * sizeof(Box));
    layout->grid_letters = calloc(cell_count, sizeof(Box));
    if (layout->cells == NULL || layout->grid_letters == NULL)
        goto error;

    fill_cells(layout, vlines, hlines);
    int n = sort_components(layout, lab, grid_id, vlines, hlines, outside);
    if (find_words(img, layout, outside, n) != 0)
        goto error;

    free(vlines);
    free(hlines);
    free(outside);
    return layout;

error:
    free(vlines);
    free(hlines);
    free(outside);
    free_layout(layout);
    return NULL;
}

/* Estimate regularly spaced letter centers when borders are missing. */
static int aligned_axis(int *values, int n, int tolerance, int *centers)
{
    qsort(values, (size_t)n, sizeof(int), compare_int);
    int count = 0;
    for (int i = 0; i < n; )
    {
        int j = i + 1;
        long sum = values[i];
        while (j < n && values[j] - sum / (j - i) <= tolerance)
            sum += values[j++];
        if (j - i >= MIN_GRID_SIZE - 1)
            centers[count++] = (int)(sum / (j - i));
        i = j;
    }
    /* Keep the longest run with approximately constant spacing. */
    int best = 0;
    int start = 0;
    for (int i = 0; i + 1 < count; i++)
    {
        int step = centers[i + 1] - centers[i];
        if (step <= tolerance * 2)
            continue;
        int j = i + 2;
        while (j < count && abs(centers[j] - centers[j - 1] - step)
                <= max_int(2, step / 7))
            j++;
        if (j - i > best)
        {
            best = j - i;
            start = i;
        }
    }
    memmove(centers, centers + start, (size_t)best * sizeof(int));
    return best;
}

static int centers_to_lines(int *centers, int n, int limit)
{
    int last = centers[n - 1] + (centers[n - 1] - centers[n - 2]) / 2;
    int first = centers[0] - (centers[1] - centers[0]) / 2;
    for (int i = n - 1; i > 0; i--)
        centers[i] = (centers[i] + centers[i - 1]) / 2;
    centers[0] = max_int(0, first);
    centers[n] = min_int(limit, last);
    return n + 1;
}

/* Fallback: use the dominant letter height and the regular grid lattice. */
static Layout *build_aligned_layout(const BinaryImage *img,
                                    const Labeling *lab)
{
    if (lab->count < MIN_GRID_SIZE * MIN_GRID_SIZE)
        return NULL;
    size_t size = (size_t)lab->count + 1;
    int *heights = malloc(size * sizeof(int));
    int *xs = malloc(size * sizeof(int));
    int *ys = malloc(size * sizeof(int));
    int *vlines = malloc(size * sizeof(int));
    int *hlines = malloc(size * sizeof(int));
    Box *outside = malloc(size * sizeof(Box));
    Layout *layout = calloc(1, sizeof(Layout));
    if (!heights || !xs || !ys || !vlines || !hlines || !outside || !layout)
        goto error;
    int n = 0;
    for (int i = 0; i < lab->count; i++)
    {
        Box b = component_box(&lab->comps[i]);
        if (b.h >= 5 && b.w <= b.h * 2 && b.h < img->height / 5
            && lab->comps[i].count >= MIN_COMPONENT_PIXELS)
            heights[n++] = b.h;
    }
    if (n < MIN_GRID_SIZE * MIN_GRID_SIZE)
        goto error;
    qsort(heights, (size_t)n, sizeof(int), compare_int);
    int height = heights[n / 2];
    int band = max_int(2, height / 8);
    n = 0;
    for (int i = 0; i < lab->count; i++)
    {
        Box b = component_box(&lab->comps[i]);
        if (abs(b.h - height) <= band && b.w <= b.h * 2
            && lab->comps[i].count >= MIN_COMPONENT_PIXELS)
        {
            xs[n] = b.x + b.w / 2;
            ys[n++] = b.y + b.h / 2;
        }
    }
    int tolerance = max_int(2, height / 3);
    int cols = aligned_axis(xs, n, tolerance, vlines);
    int rows = aligned_axis(ys, n, tolerance, hlines);
    if (cols < MIN_GRID_SIZE || rows < MIN_GRID_SIZE)
        goto error;
    centers_to_lines(vlines, cols, img->width);
    centers_to_lines(hlines, rows, img->height);
    layout->grid = (Box){vlines[0], hlines[0],
        vlines[cols] - vlines[0], hlines[rows] - hlines[0]};
    layout->rows = rows;
    layout->cols = cols;
    size_t cells = (size_t)rows * cols;
    if (cells > (size_t)n * 2)
        goto error;
    layout->cells = malloc(cells * sizeof(Box));
    layout->grid_letters = calloc(cells, sizeof(Box));
    if (!layout->cells || !layout->grid_letters)
        goto error;
    fill_cells(layout, vlines, hlines);
    int words = sort_components(layout, lab, -1, vlines, hlines, outside);
    size_t found = 0;
    for (size_t i = 0; i < cells; i++)
        if (layout->grid_letters[i].w > 0)
            found++;
    if (found * 10 < cells * 9 || find_words(img, layout, outside, words))
        goto error;
    free(heights);
    free(xs);
    free(ys);
    free(vlines);
    free(hlines);
    free(outside);
    return layout;

error:
    free(heights);
    free(xs);
    free(ys);
    free(vlines);
    free(hlines);
    free(outside);
    free_layout(layout);
    return NULL;
}

Layout *detect_layout(const BinaryImage *img)
{
    Labeling lab;
    if (label_components(img, &lab) != 0)
    {
        fprintf(stderr, "detect_layout: out of memory\n");
        return NULL;
    }
    Layout *layout = build_layout(img, &lab);
    if (layout == NULL)
        layout = build_aligned_layout(img, &lab);
    free_labeling(&lab);
    return layout;
}

void free_layout(Layout *layout)
{
    if (layout == NULL)
        return;
    for (int i = 0; i < layout->word_count; i++)
        free(layout->words[i].letters);
    free(layout->words);
    free(layout->cells);
    free(layout->grid_letters);
    free(layout);
}

void print_layout(const Layout *layout)
{
    int found = 0;
    for (int i = 0; i < layout->rows * layout->cols; i++)
        if (layout->grid_letters[i].w > 0)
            found++;

    printf("Grid: position (%d, %d), size %d x %d pixels\n",
           layout->grid.x, layout->grid.y, layout->grid.w, layout->grid.h);
    printf("      %d rows x %d columns, %d / %d letters found\n",
           layout->rows, layout->cols, found, layout->rows * layout->cols);

    if (layout->word_count == 0)
    {
        printf("Word list: not found\n");
        return;
    }
    printf("Word list: position (%d, %d), size %d x %d pixels, %d words\n",
           layout->list.x, layout->list.y, layout->list.w, layout->list.h,
           layout->word_count);
    for (int i = 0; i < layout->word_count; i++)
    {
        const WordBox *word = &layout->words[i];
        printf("  word %2d: %2d letters at (%d, %d)\n", i,
               word->letter_count, word->box.x, word->box.y);
    }
}

/* ------------------------------------------------------------------ */
/*                    Drawing and saving the results                  */
/* ------------------------------------------------------------------ */

static Uint32 *pixel_at(SDL_Surface *surface, int x, int y)
{
    Uint8 *row = (Uint8 *)surface->pixels + y * surface->pitch;
    return (Uint32 *)row + x;
}

/* Draws the outline of a box, just outside of it. */
static void draw_box(SDL_Surface *s, Box b, Uint32 color, int thickness)
{
    int t = thickness;
    SDL_Rect edges[4] = {
        { b.x - t, b.y - t, b.w + 2 * t, t }, // top
        { b.x - t, b.y + b.h, b.w + 2 * t, t }, // bottom
        { b.x - t, b.y, t, b.h }, // left
        { b.x + b.w, b.y, t, b.h }, // right
    };
    for (int i = 0; i < 4; i++)
        SDL_FillRect(s, &edges[i], color);
}

SDL_Surface *draw_layout(SDL_Surface *image, const Layout *layout)
{
    SDL_Surface *s =
        SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_ARGB8888, 0);
    if (s == NULL)
        return NULL;

    Uint32 red = SDL_MapRGB(s->format, 230, 30, 30);
    Uint32 green = SDL_MapRGB(s->format, 20, 170, 20);
    Uint32 orange = SDL_MapRGB(s->format, 255, 140, 0);
    Uint32 blue = SDL_MapRGB(s->format, 30, 80, 230);
    Uint32 magenta = SDL_MapRGB(s->format, 200, 0, 200);

    draw_box(s, layout->grid, red, 3);
    for (int i = 0; i < layout->rows * layout->cols; i++)
        if (layout->grid_letters[i].w > 0)
            draw_box(s, layout->grid_letters[i], green, 1);

    if (layout->word_count > 0)
        draw_box(s, grow_box(layout->list, 6), orange, 3);
    for (int i = 0; i < layout->word_count; i++)
    {
        const WordBox *word = &layout->words[i];
        draw_box(s, grow_box(word->box, 3), blue, 2);
        for (int j = 0; j < word->letter_count; j++)
            draw_box(s, word->letters[j], magenta, 1);
    }
    return s;
}

int make_directory(const char *path)
{
    if (mkdir(path, 0755) != 0 && errno != EEXIST)
    {
        fprintf(stderr, "cannot create %s: %s\n", path, strerror(errno));
        return -1;
    }
    return 0;
}

/* Copies the ink of one box into a new black and white image,
   with a white margin around it. */
static SDL_Surface *crop_letter(const BinaryImage *img, Box b)
{
    int p = LETTER_PADDING;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(
        0, b.w + 2 * p, b.h + 2 * p, 32, SDL_PIXELFORMAT_ARGB8888);
    if (s == NULL)
        return NULL;

    Uint32 black = SDL_MapRGB(s->format, 0, 0, 0);
    Uint32 white = SDL_MapRGB(s->format, 255, 255, 255);
    SDL_FillRect(s, NULL, white);

    SDL_LockSurface(s);
    for (int y = 0; y < b.h; y++)
        for (int x = 0; x < b.w; x++)
            if (img->pixels[(b.y + y) * img->width + b.x + x])
                *pixel_at(s, x + p, y + p) = black;
    SDL_UnlockSurface(s);
    return s;
}

/* Saves one letter. Returns 1 if saved, 0 on error. */
static int save_letter(const BinaryImage *img, Box b, const char *path)
{
    SDL_Surface *s = crop_letter(img, b);
    if (s == NULL)
        return 0;
    int saved = IMG_SavePNG(s, path) == 0;
    if (!saved)
        fprintf(stderr, "cannot save %s: %s\n", path, IMG_GetError());
    SDL_FreeSurface(s);
    return saved;
}

int save_letters(const BinaryImage *img, const Layout *layout,
                 const char *dir)
{
    char grid_dir[PATH_SIZE];
    char words_dir[PATH_SIZE];
    char path[PATH_SIZE * 2];
    int saved = 0;

    snprintf(grid_dir, sizeof(grid_dir), "%s/grid", dir);
    snprintf(words_dir, sizeof(words_dir), "%s/words", dir);
    if (make_directory(dir) != 0 || make_directory(grid_dir) != 0
        || make_directory(words_dir) != 0)
        return -1;

    for (int r = 0; r < layout->rows; r++)
    {
        for (int c = 0; c < layout->cols; c++)
        {
            Box letter = layout->grid_letters[r * layout->cols + c];
            if (letter.w == 0)
                continue;
            snprintf(path, sizeof(path), "%s/row_%02d_col_%02d.png",
                     grid_dir, r, c);
            saved += save_letter(img, letter, path);
        }
    }

    for (int i = 0; i < layout->word_count; i++)
    {
        const WordBox *word = &layout->words[i];
        for (int j = 0; j < word->letter_count; j++)
        {
            snprintf(path, sizeof(path), "%s/word_%02d_letter_%02d.png",
                     words_dir, i, j);
            saved += save_letter(img, word->letters[j], path);
        }
    }
    return saved;
}

/* ------------------------------------------------------------------ */
/*                 Normalized letters (neural network)                */
/* ------------------------------------------------------------------ */

CharacterImage *extract_character(const BinaryImage *img, Box box)
{
    int size = CHARACTER_SIZE;
    int margin = 1;

    CharacterImage *character = malloc(sizeof(CharacterImage));
    if (character == NULL)
        return NULL;
    character->width = size;
    character->height = size;
    character->pixels = calloc((size_t)size * size, 1);
    if (character->pixels == NULL)
    {
        free(character);
        return NULL;
    }
    if (box.w <= 0 || box.h <= 0)
        return character;

    // same scale on both axes so the letter is not deformed,
    // then center it in the square
    double scale = (double)max_int(box.w, box.h) / (size - 2 * margin);
    double offset_x = (size - box.w / scale) / 2.0;
    double offset_y = (size - box.h / scale) / 2.0;

    // each output pixel looks at 3 x 3 points of the letter and
    // becomes ink if at least 3 of them are ink
    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            int hits = 0;
            for (int sy = 0; sy < 3; sy++)
            {
                for (int sx = 0; sx < 3; sx++)
                {
                    double fx = (x + (sx + 0.5) / 3.0 - offset_x) * scale;
                    double fy = (y + (sy + 0.5) / 3.0 - offset_y) * scale;
                    if (fx < 0 || fy < 0 || fx >= box.w || fy >= box.h)
                        continue;
                    int px = box.x + (int)fx;
                    int py = box.y + (int)fy;
                    hits += img->pixels[py * img->width + px];
                }
            }
            character->pixels[y * size + x] = hits >= 3;
        }
    }
    return character;
}

void free_character(CharacterImage *character)
{
    if (character == NULL)
        return;
    free(character->pixels);
    free(character);
}

void print_character(const CharacterImage *character)
{
    for (int y = 0; y < character->height; y++)
    {
        for (int x = 0; x < character->width; x++)
            putchar(character->pixels[y * character->width + x] ? '#'
                                                                 : '.');
        putchar('\n');
    }
}
