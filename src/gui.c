#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "../include/gui.h"

#define BTN_ROT_M5 1
#define BTN_ROT_M1 2
#define BTN_ROT_P1 3
#define BTN_ROT_P5 4
#define BTN_ROT_RST 5
#define BTN_VIEW_ORIG 6
#define BTN_VIEW_GRAY 7
#define BTN_VIEW_BIN 8
#define BTN_VIEW_DET 9
#define BTN_SOLVE 10
#define BTN_AUTO 11
#define BTN_CLEAN 12
#define BTN_SAVE 13

//5x7 bitmap glyphs: A-Z (0..25), 0-9 (26..35), punctuation (36..48)
char gui_font[49][7] = {
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, //A
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}, //B
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, //C
    {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}, //D
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, //E
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}, //F
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, //G
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, //H
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, //I
    {0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C}, //J
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, //K
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}, //L
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, //M
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}, //N
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, //O
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, //P
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, //Q
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, //R
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, //S
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, //T
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, //U
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, //V
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, //W
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}, //X
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, //Y
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}, //Z
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, //0
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, //1
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, //2
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}, //3
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, //4
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, //5
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, //6
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, //7
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, //8
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}, //9
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, //space
    {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}, //:
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}, //-
    {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}, //+
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}, //.
    {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}, //(
    {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}, //)
    {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}, //>
    {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}, ///
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}, //?
    {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}, //!
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}, //_
    {0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13}  //%
};

//find bitmap font index for an ascii char (fallback to '?')
int gui_glyph_index(char c)
{
    unsigned char u = (unsigned char)toupper((unsigned char)c);

    //letters A-Z
    if (u >= 'A' && u <= 'Z')
    {
        return u - 'A';
    }

    //digits 0-9
    if (u >= '0' && u <= '9')
    {
        return 26 + (u - '0');
    }

    //supported symbols
    if (u == ' ')
    {
        return 36;
    }
    if (u == ':')
    {
        return 37;
    }
    if (u == '-')
    {
        return 38;
    }
    if (u == '+')
    {
        return 39;
    }
    if (u == '.')
    {
        return 40;
    }
    if (u == '(')
    {
        return 41;
    }
    if (u == ')')
    {
        return 42;
    }
    if (u == '>')
    {
        return 43;
    }
    if (u == '/')
    {
        return 44;
    }
    if (u == '?')
    {
        return 45;
    }
    if (u == '!')
    {
        return 46;
    }
    if (u == '_')
    {
        return 47;
    }
    if (u == '%')
    {
        return 48;
    }

    return 45;
}

//render text string pixel by pixel using 5x7 bitmap font (no sdl_ttf needed)
void gui_draw_text(SDL_Renderer *ren, char *text, int x, int y, int scale)
{
    if (ren == NULL || text == NULL)
    {
        return;
    }

    int cursor_x = x;

    //iterate through each char of string
    for (int i = 0; text[i] != '\0'; i++)
    {
        int idx = gui_glyph_index(text[i]);

        //draw 5x7 grid of scaled pixels for current glyph
        for (int row = 0; row < 7; row++)
        {
            unsigned char bits = gui_font[idx][row];
            for (int col = 0; col < 5; col++)
            {
                if ((bits >> (4 - col)) & 1)
                {
                    SDL_Rect px = {
                        cursor_x + col * scale,
                        y + row * scale,
                        scale,
                        scale
                    };
                    SDL_RenderFillRect(ren, &px);
                }
            }
        }

        //advance cursor by glyph width + 1px spacing
        cursor_x += 6 * scale;
    }

    return;
}

//draw thick line between 2 points using interpolated squares
void gui_draw_thick_line(SDL_Renderer *ren, int x0, int y0,
                         int x1, int y1, int rad)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int steps = dx > dy ? dx : dy;

    //single point case when start == end
    if (steps == 0)
    {
        SDL_Rect pt = {x0 - rad, y0 - rad, rad * 2 + 1, rad * 2 + 1};
        SDL_RenderFillRect(ren, &pt);
        return;
    }

    //step along segment and stamp square brush of radius rad
    for (int i = 0; i <= steps; i++)
    {
        double t = (double)i / (double)steps;
        int cx = (int)(x0 + t * (x1 - x0) + 0.5);
        int cy = (int)(y0 + t * (y1 - y0) + 0.5);
        SDL_Rect pt = {cx - rad, cy - rad, rad * 2 + 1, rad * 2 + 1};
        SDL_RenderFillRect(ren, &pt);
    }

    return;
}

//apply active view filter (orig/gray/bin/det) and rebuild sdl texture
void gui_refresh_texture(AppState *state)
{
    //destroy previous gpu texture before recreating
    if (state->texture != NULL)
    {
        SDL_DestroyTexture(state->texture);
        state->texture = NULL;
    }
    if (state->current_img == NULL)
    {
        return;
    }

    //work on copy so current_img stays intact
    SDL_Surface *surf = SDL_ConvertSurface(
        state->current_img, state->current_img->format, 0);
    if (surf == NULL)
    {
        return;
    }

    //apply preprocessing visualization based on selected mode
    if (state->view_mode == VIEW_GRAY)
    {
        prepare_grayscale(surf, state->clean_enabled);
    }
    else if (state->view_mode == VIEW_BIN)
    {
        prepare_grayscale(surf, state->clean_enabled);
        int th = otsu_threshold(surf);
        to_black_and_white(surf, th);
    }
    else if (state->view_mode == VIEW_DETECT)
    {
        SDL_Surface *work = SDL_ConvertSurface(
            surf, surf->format, 0);
        Layout *lay = NULL;
        if (work != NULL)
        {
            if (state->clean_enabled)
                prepare_grayscale(work, 1);
            lay = pipeline_detect_from_surface(work, NULL);
            SDL_FreeSurface(work);
        }
        if (lay != NULL)
        {
            SDL_Surface *drawn = draw_layout(surf, lay);
            free_layout(lay);
            if (drawn != NULL)
            {
                SDL_FreeSurface(surf);
                surf = drawn;
            }
        }
    }

    //upload surface to texture and free temp cpu surface
    state->texture = SDL_CreateTextureFromSurface(state->renderer, surf);
    SDL_FreeSurface(surf);

    return;
}

//rotate base_img by updated angle, reset old results and refresh view
void gui_apply_rotation(AppState *state, double delta)
{
    if (state->base_img == NULL)
    {
        return;
    }

    //delta == 0 resets angle, otherwise add delta deg
    if (delta == 0.0)
    {
        state->angle = 0.0;
    }
    else
    {
        state->angle += delta;
    }

    //invalidate old solver results since grid geometry changed
    if (state->result != NULL)
    {
        free_pipeline_result(state->result);
        state->result = NULL;
    }
    state->selected_word = -1;

    if (state->current_img != NULL)
    {
        SDL_FreeSurface(state->current_img);
        state->current_img = NULL;
    }

    //always rotate from clean base_img to avoid cumulative blur
    if (fabs(state->angle) < 1e-6)
    {
        state->current_img = SDL_ConvertSurface(
            state->base_img, state->base_img->format, 0);
    }
    else
    {
        state->current_img = rotate_image(state->base_img, state->angle);
    }

    snprintf(state->status_msg, sizeof(state->status_msg),
             "ANGLE: %.1f DEG", state->angle);
    gui_refresh_texture(state);

    return;
}

//run full ocr+mlp+solver pipeline on current_img and store results
void gui_solve_current(AppState *state)
{
    if (state->current_img == NULL || state->net == NULL)
    {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "NO IMAGE OR NETWORK");
        return;
    }

    //free previous run before solving again
    if (state->result != NULL)
    {
        free_pipeline_result(state->result);
        state->result = NULL;
    }
    state->selected_word = -1;

    //execute detection, neural prediction and fuzzy solver
    SDL_Surface *work = SDL_ConvertSurface(
        state->current_img, state->current_img->format, 0);
    if (work == NULL)
    {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "IMAGE COPY FAILED");
        return;
    }
    if (state->clean_enabled)
        prepare_grayscale(work, 1);
    state->result = pipeline_run(work, state->net);
    SDL_FreeSurface(work);
    if (state->result == NULL)
    {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "DETECTION FAILED");
        return;
    }

    //count how many words were successfully located
    int found_count = 0;
    for (int i = 0; i < state->result->result_count; i++)
    {
        if (state->result->results[i].found)
        {
            found_count++;
        }
    }

    snprintf(state->status_msg, sizeof(state->status_msg),
             "FOUND %d / %d WORDS",
             found_count, state->result->result_count);
    state->view_mode = VIEW_SOLVE;
    gui_refresh_texture(state);

    return;
}

//init sidebar button hitboxes, labels and action ids
void gui_setup_buttons(AppState *state)
{
    GuiButton *b = state->buttons;

    //rotation control buttons
    b[0] = (GuiButton){{915, 75, 48, 30}, "-5", BTN_ROT_M5};
    b[1] = (GuiButton){{968, 75, 48, 30}, "-1", BTN_ROT_M1};
    b[2] = (GuiButton){{1021, 75, 48, 30}, "+1", BTN_ROT_P1};
    b[3] = (GuiButton){{1074, 75, 48, 30}, "+5", BTN_ROT_P5};
    b[4] = (GuiButton){{1127, 75, 48, 30}, "RST", BTN_ROT_RST};
    b[10] = (GuiButton){{1180, 75, 65, 30}, "AUTO", BTN_AUTO};

    //pipeline intermediate view buttons
    b[5] = (GuiButton){{915, 145, 78, 30}, "ORIG", BTN_VIEW_ORIG};
    b[6] = (GuiButton){{1000, 145, 78, 30}, "GRAY", BTN_VIEW_GRAY};
    b[7] = (GuiButton){{1085, 145, 78, 30}, "BIN", BTN_VIEW_BIN};
    b[8] = (GuiButton){{1170, 145, 75, 30}, "DET", BTN_VIEW_DET};

    //main solve trigger button
    b[9] = (GuiButton){{915, 190, 160, 38}, "RUN SOLVER", BTN_SOLVE};
    b[11] = (GuiButton){{1081, 190, 82, 38}, "CLEAN", BTN_CLEAN};
    b[12] = (GuiButton){{1169, 190, 76, 38}, "SAVE", BTN_SAVE};

    return;
}

//init sdl2 window, renderer and default app state
AppState *gui_init(Network *net)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return NULL;
    }

    //calloc zeroes all pointers and flags safely
    AppState *state = calloc(1, sizeof(AppState));
    if (state == NULL)
    {
        SDL_Quit();
        return NULL;
    }

    state->window = SDL_CreateWindow(
        "OCR Word Search Solver",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_WIDTH, WIN_HEIGHT, SDL_WINDOW_SHOWN);
    if (state->window == NULL)
    {
        free(state);
        SDL_Quit();
        return NULL;
    }

    state->renderer = SDL_CreateRenderer(
        state->window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (state->renderer == NULL)
    {
        SDL_DestroyWindow(state->window);
        free(state);
        SDL_Quit();
        return NULL;
    }

    //enable alpha blending for semi-transparent solution highlights
    SDL_SetRenderDrawBlendMode(state->renderer, SDL_BLENDMODE_BLEND);
    state->net = net;
    state->view_mode = VIEW_ORIG;
    state->selected_word = -1;
    state->running = 1;
    snprintf(state->status_msg, sizeof(state->status_msg),
             "DROP IMAGE FILE TO START");
    gui_setup_buttons(state);

    return state;
}

//free all sdl resources, pipeline results and app state
void gui_free(AppState *state)
{
    if (state == NULL)
    {
        return;
    }

    //free from inner allocations to outer struct
    if (state->result != NULL)
    {
        free_pipeline_result(state->result);
    }
    if (state->texture != NULL)
    {
        SDL_DestroyTexture(state->texture);
    }
    if (state->current_img != NULL)
    {
        SDL_FreeSurface(state->current_img);
    }
    if (state->base_img != NULL)
    {
        SDL_FreeSurface(state->base_img);
    }
    if (state->renderer != NULL)
    {
        SDL_DestroyRenderer(state->renderer);
    }
    if (state->window != NULL)
    {
        SDL_DestroyWindow(state->window);
    }

    free(state);
    SDL_Quit();
    return;
}

//load image from path, reset angle/results and update texture
int gui_load_file(AppState *state, char *path)
{
    if (state == NULL || path == NULL)
    {
        return 0;
    }

    SDL_Surface *loaded = load_image(path);
    if (loaded == NULL)
    {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "FAILED TO LOAD IMAGE");
        return 0;
    }

    //clean previous image and results before assigning new one
    if (state->result != NULL)
    {
        free_pipeline_result(state->result);
        state->result = NULL;
    }
    if (state->base_img != NULL)
    {
        SDL_FreeSurface(state->base_img);
    }
    if (state->current_img != NULL)
    {
        SDL_FreeSurface(state->current_img);
    }

    state->clean_enabled = 0;
    state->base_img = loaded;
    state->current_img = SDL_ConvertSurface(loaded, loaded->format, 0);
    state->angle = 0.0;
    state->view_mode = VIEW_ORIG;
    state->selected_word = -1;
    snprintf(state->status_msg, sizeof(state->status_msg), "IMAGE LOADED");
    gui_refresh_texture(state);
    return 1;
}

/* Draw a closed capsule around a word without covering its letters. */
static void draw_word_outline(SDL_Renderer *ren, int x0, int y0,
                              int x1, int y1, double radius)
{
    const double pi = 3.14159265358979323846;
    double angle = (x0 == x1 && y0 == y1) ? 0.0 :
        atan2((double)y1 - y0, (double)x1 - x0);
    int thickness = (int)lround(radius * 0.13);
    if (thickness < 1)
        thickness = 1;
    for (int k = 0; k < thickness; k++)
    {
        double r = radius - k;
        SDL_Point points[35];
        for (int j = 0; j <= 16; j++)
        {
            double a = angle - pi / 2.0 + pi * j / 16.0;
            points[j].x = x1 + (int)lround(r * cos(a));
            points[j].y = y1 + (int)lround(r * sin(a));
            a += pi;
            points[17 + j].x = x0 + (int)lround(r * cos(a));
            points[17 + j].y = y0 + (int)lround(r * sin(a));
        }
        points[34] = points[0];
        SDL_RenderDrawLines(ren, points, 35);
    }
}

/* Shared by the preview and the full-resolution exported image. */
static void render_word_outlines(AppState *state, SDL_Renderer *ren,
                                 SDL_Rect dst, double scale, int selected)
{
    if (state->result == NULL)
        return;
    Layout *lay = state->result->layout;
    if (lay == NULL || lay->cells == NULL)
        return;

    for (int i = 0; i < state->result->result_count; i++)
    {
        WordResult wr = state->result->results[i];
        if (!wr.found || (selected >= 0 && selected != i))
            continue;
        if (wr.x0 < 0 || wr.x0 >= lay->cols || wr.x1 < 0 ||
            wr.x1 >= lay->cols || wr.y0 < 0 || wr.y0 >= lay->rows ||
            wr.y1 < 0 || wr.y1 >= lay->rows)
            continue;
        Box c0 = lay->cells[wr.y0 * lay->cols + wr.x0];
        Box c1 = lay->cells[wr.y1 * lay->cols + wr.x1];
        int sx0 = dst.x + (int)((c0.x + c0.w / 2.0) * scale);
        int sy0 = dst.y + (int)((c0.y + c0.h / 2.0) * scale);
        int sx1 = dst.x + (int)((c1.x + c1.w / 2.0) * scale);
        int sy1 = dst.y + (int)((c1.y + c1.h / 2.0) * scale);
        int dim = c0.w < c0.h ? c0.w : c0.h;
        double radius = fmax(2.0, dim * scale * 0.43);
        if (selected == i)
            SDL_SetRenderDrawColor(ren, 217, 119, 6, 255);
        else
            SDL_SetRenderDrawColor(ren, 5, 150, 105, 255);
        draw_word_outline(ren, sx0, sy0, sx1, sy1, radius);
    }
}

/* Save the rotated original and all found words, without the sidebar. */
static void gui_save_solution(AppState *state)
{
    if (state->current_img == NULL || state->result == NULL)
    {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "RUN SOLVER FIRST");
        return;
    }
    SDL_Surface *out = SDL_ConvertSurface(state->current_img,
                                          state->current_img->format, 0);
    if (out == NULL)
    {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "IMAGE COPY FAILED");
        return;
    }
    SDL_Renderer *ren = SDL_CreateSoftwareRenderer(out);
    if (ren == NULL)
    {
        SDL_FreeSurface(out);
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "SAVE RENDERER FAILED");
        return;
    }
    SDL_Rect dst = {0, 0, out->w, out->h};
    render_word_outlines(state, ren, dst, 1.0, -1);
    SDL_RenderPresent(ren);
    SDL_DestroyRenderer(ren);

    /* Select a new filename to preserve previous exports. */
    char path[64] = "solved.png";
    int index = 0;
    FILE *existing = fopen(path, "rb");
    while (existing != NULL && index < 9999)
    {
        fclose(existing);
        index++;
        snprintf(path, sizeof(path), "solved-%d.png", index);
        existing = fopen(path, "rb");
    }
    int saved = 0;
    if (existing != NULL)
        fclose(existing);
    else
        saved = save_image(out, path) == 0;
    SDL_FreeSurface(out);
    if (saved)
    {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "SAVED %s", path);
        printf("Saved %s\n", path);
    }
    else
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "SAVE FAILED");
}

//dispatch button action based on clicked button id
void gui_handle_button(AppState *state, int id)
{
    if (id == BTN_ROT_M5)
    {
        gui_apply_rotation(state, -5.0);
    }
    else if (id == BTN_ROT_M1)
    {
        gui_apply_rotation(state, -1.0);
    }
    else if (id == BTN_ROT_P1)
    {
        gui_apply_rotation(state, 1.0);
    }
    else if (id == BTN_ROT_P5)
    {
        gui_apply_rotation(state, 5.0);
    }
    else if (id == BTN_ROT_RST)
    {
        gui_apply_rotation(state, 0.0);
    }
    else if (id == BTN_AUTO && state->base_img != NULL)
    {
        SDL_Surface *work = SDL_ConvertSurface(
            state->base_img, state->base_img->format, 0);
        if (work == NULL)
            return;
        if (state->clean_enabled)
            prepare_grayscale(work, 1);
        double angle = detect_rotation_angle(work);
        SDL_FreeSurface(work);
        state->view_mode = VIEW_ORIG;
        if (fabs(angle) < 1e-6)
            gui_apply_rotation(state, 0.0);
        else if (fabs(angle - state->angle) > 1e-6)
            gui_apply_rotation(state, angle - state->angle);
        else
            gui_refresh_texture(state);
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "AUTO ANGLE: %.1f DEG", state->angle);
    }
    else if (id == BTN_CLEAN && state->current_img != NULL)
    {
        state->clean_enabled = !state->clean_enabled;
        free_pipeline_result(state->result);
        state->result = NULL;
        state->selected_word = -1;
        state->view_mode = VIEW_GRAY;
        gui_refresh_texture(state);
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "CLEAN %s", state->clean_enabled ? "ON" : "OFF");
    }
    else if (id == BTN_VIEW_ORIG)
    {
        state->view_mode = VIEW_ORIG;
        gui_refresh_texture(state);
    }
    else if (id == BTN_VIEW_GRAY)
    {
        state->view_mode = VIEW_GRAY;
        gui_refresh_texture(state);
    }
    else if (id == BTN_VIEW_BIN)
    {
        state->view_mode = VIEW_BIN;
        gui_refresh_texture(state);
    }
    else if (id == BTN_VIEW_DET)
    {
        state->view_mode = VIEW_DETECT;
        gui_refresh_texture(state);
    }
    else if (id == BTN_SOLVE)
    {
        gui_solve_current(state);
    }
    else if (id == BTN_SAVE)
    {
        gui_save_solution(state);
    }
    else
    {
        NULL;
    }
    return;
}

//check mouse click against sidebar buttons and detected word list
void gui_handle_click(AppState *state, int mx, int my)
{
    //check sidebar control buttons first
    for (int i = 0; i < BTN_COUNT; i++)
    {
        SDL_Rect r = state->buttons[i].rect;
        if (mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h)
        {
            gui_handle_button(state, state->buttons[i].id);
            return;
        }
    }

    //check click on displayed word list rows to toggle single-word highlight
    if (state->result != NULL && state->result->result_count > 0)
    {
        int list_y = 285;
        int row_h = 24;
        for (int i = 0; i < state->result->result_count &&
             (list_y + (i + 1) * row_h) <= 690; i++)
        {
            int ry = list_y + i * row_h;
            if (mx >= 915 && mx <= 1245 && my >= ry && my <= ry + row_h)
            {
                if (state->selected_word == i)
                {
                    state->selected_word = -1;
                }
                else
                {
                    state->selected_word = i;
                }
                return;
            }
        }
    }
    return;
}

//draw colored highlight lines over found words on the grid
void gui_render_solution_lines(AppState *state, SDL_Rect dst, double scale)
{
    if (state->view_mode == VIEW_SOLVE)
        render_word_outlines(state, state->renderer, dst, scale,
                             state->selected_word);
}

//render full frame: background, image viewport, sidebar and word list
void gui_render(AppState *state)
{
    SDL_Renderer *ren = state->renderer;

    //clear window with dark background
    SDL_SetRenderDrawColor(ren, 17, 24, 39, 255);
    SDL_RenderClear(ren);

    //draw left viewport frame for image
    SDL_Rect view = {20, 20, 860, 680};
    SDL_SetRenderDrawColor(ren, 31, 41, 55, 255);
    SDL_RenderFillRect(ren, &view);

    //fit image inside viewport keeping aspect ratio
    if (state->texture != NULL && state->current_img != NULL)
    {
        double sx = (double)(view.w - 20) / state->current_img->w;
        double sy = (double)(view.h - 20) / state->current_img->h;
        double scale = sx < sy ? sx : sy;
        int dw = (int)(state->current_img->w * scale);
        int dh = (int)(state->current_img->h * scale);
        SDL_Rect dst = {
            view.x + (view.w - dw) / 2,
            view.y + (view.h - dh) / 2,
            dw,
            dh
        };
        SDL_RenderCopy(ren, state->texture, NULL, &dst);
        gui_render_solution_lines(state, dst, scale);
    }
    else
    {
        SDL_SetRenderDrawColor(ren, 156, 163, 175, 255);
        gui_draw_text(ren, "DROP IMAGE HERE OR PASS VIA CLI", 230, 350, 2);
    }

    //draw right sidebar panel
    SDL_Rect side = {900, 20, 360, 680};
    SDL_SetRenderDrawColor(ren, 31, 41, 55, 255);
    SDL_RenderFillRect(ren, &side);

    //draw title and current angle label
    SDL_SetRenderDrawColor(ren, 59, 130, 246, 255);
    gui_draw_text(ren, "OCR WORD SEARCH", 915, 32, 2);

    char rot_buf[48];
    snprintf(rot_buf, sizeof(rot_buf), "ROTATION: %.1f DEG", state->angle);
    SDL_SetRenderDrawColor(ren, 209, 213, 219, 255);
    gui_draw_text(ren, rot_buf, 915, 58, 1);

    SDL_SetRenderDrawColor(ren, 209, 213, 219, 255);
    gui_draw_text(ren, "PIPELINE VIEW:", 915, 125, 1);

    //draw all interactive buttons
    for (int i = 0; i < BTN_COUNT; i++)
    {
        GuiButton btn = state->buttons[i];
        int active = 0;
        if ((btn.id == BTN_CLEAN && state->clean_enabled) ||
            (btn.id == BTN_VIEW_ORIG && state->view_mode == VIEW_ORIG) ||
            (btn.id == BTN_VIEW_GRAY && state->view_mode == VIEW_GRAY) ||
            (btn.id == BTN_VIEW_BIN && state->view_mode == VIEW_BIN) ||
            (btn.id == BTN_VIEW_DET && state->view_mode == VIEW_DETECT))
        {
            active = 1;
        }

        if (btn.id == BTN_SOLVE)
        {
            SDL_SetRenderDrawColor(ren, 16, 185, 129, 255);
        }
        else if (active)
        {
            SDL_SetRenderDrawColor(ren, 37, 99, 235, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(ren, 55, 65, 81, 255);
        }
        SDL_RenderFillRect(ren, &btn.rect);

        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        int tx = btn.rect.x + 10;
        int ty = btn.rect.y + (btn.rect.h - 14) / 2;
        gui_draw_text(ren, btn.label, tx, ty, 2);
    }

    //draw status message
    SDL_SetRenderDrawColor(ren, 250, 204, 21, 255);
    gui_draw_text(ren, state->status_msg, 915, 242, 1);

    //draw detected words list and coordinates
    SDL_SetRenderDrawColor(ren, 156, 163, 175, 255);
    gui_draw_text(ren, "WORDS LIST:", 915, 265, 1);

    if (state->result != NULL && state->result->data != NULL)
    {
        int list_y = 285;
        int row_h = 24;
        for (int i = 0; i < state->result->result_count &&
             (list_y + (i + 1) * row_h) <= 690; i++)
        {
            int ry = list_y + i * row_h;

            //highlight row if selected by user click
            if (state->selected_word == i)
            {
                SDL_SetRenderDrawColor(ren, 55, 65, 81, 255);
                SDL_Rect sel = {915, ry - 2, 330, row_h - 2};
                SDL_RenderFillRect(ren, &sel);
            }

            WordResult wr = state->result->results[i];
            char line[64];
            if (wr.found)
            {
                SDL_SetRenderDrawColor(ren, 52, 211, 153, 255);
                snprintf(line, sizeof(line), "%s (%d,%d)->(%d,%d)",
                         state->result->data->words[i],
                         wr.x0, wr.y0, wr.x1, wr.y1);
            }
            else
            {
                SDL_SetRenderDrawColor(ren, 248, 113, 113, 255);
                snprintf(line, sizeof(line), "%s : NOT FOUND",
                         state->result->data->words[i]);
            }
            gui_draw_text(ren, line, 920, ry + 4, 1);
        }
    }

    SDL_RenderPresent(ren);
    return;
}

//main sdl event and render loop until window close
void gui_run(AppState *state)
{
    if (state == NULL)
    {
        return;
    }

    SDL_Event ev;
    while (state->running)
    {
        //poll all pending input/window events
        while (SDL_PollEvent(&ev))
        {
            if (ev.type == SDL_QUIT)
            {
                state->running = 0;
            }
            else if (ev.type == SDL_DROPFILE)
            {
                gui_load_file(state, ev.drop.file);
                SDL_free(ev.drop.file);
            }
            else if (ev.type == SDL_MOUSEBUTTONDOWN &&
                     ev.button.button == SDL_BUTTON_LEFT)
            {
                gui_handle_click(state, ev.button.x, ev.button.y);
            }
        }

        //draw updated frame
        gui_render(state);
    }
    return;
}