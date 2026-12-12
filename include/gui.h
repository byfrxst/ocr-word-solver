#ifndef GUI_H
#define GUI_H

#include <SDL2/SDL.h>
#include "preprocessing.h"
#include "segmentation.h"
#include "network.h"
#include "pipeline.h"

#define WIN_WIDTH 1280
#define WIN_HEIGHT 720

#define VIEW_ORIG 0
#define VIEW_GRAY 1
#define VIEW_BIN 2
#define VIEW_DETECT 3
#define VIEW_SOLVE 4

#define BTN_COUNT 13

typedef struct
{
    SDL_Rect rect;
    char *label;
    int id;
} GuiButton;

typedef struct
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Surface *base_img;
    SDL_Surface *current_img;
    SDL_Texture *texture;
    double angle;
    int view_mode;
    int clean_enabled;
    int selected_word;
    int running;
    char status_msg[128];
    Network *net;
    PipelineResult *result;
    GuiButton buttons[BTN_COUNT];
} AppState;

//find bitmap font index for an ascii char (fallback to '?')
int gui_glyph_index(char c);

//render text string pixel by pixel using 5x7 bitmap font (no sdl_ttf needed)
void gui_draw_text(SDL_Renderer *ren, char *text, int x, int y, int scale);

//draw thick line between 2 points using interpolated squares
void gui_draw_thick_line(SDL_Renderer *ren, int x0, int y0,
                         int x1, int y1, int rad);


//apply active view filter (orig/gray/bin/det) and rebuild sdl texture
void gui_refresh_texture(AppState *state);

//rotate base_img by updated angle, reset old results and refresh view
void gui_apply_rotation(AppState *state, double delta);

//run full ocr+mlp+solver pipeline on current_img and store results
void gui_solve_current(AppState *state);

//init sidebar button hitboxes, labels and action ids
void gui_setup_buttons(AppState *state);


//init sdl2 window, renderer and default app state
AppState *gui_init(Network *net);




//free all sdl resources, pipeline results and app state
void gui_free(AppState *state);


//load image from path, reset angle/results and update texture
int gui_load_file(AppState *state, char *path);

//dispatch button action based on clicked button id
void gui_handle_button(AppState *state, int id);

//check mouse click against sidebar buttons and detected word list
void gui_handle_click(AppState *state, int mx, int my);

//draw colored highlight lines over found words on the grid
void gui_render_solution_lines(AppState *state, SDL_Rect dst, double scale);

//render full frame: background, image viewport, sidebar and word list
void gui_render(AppState *state);


//main sdl event and render loop until window close
void gui_run(AppState *state);

#endif /* GUI_H */