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

#define BTN_COUNT 10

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
    int selected_word;
    int running;
    char status_msg[128];
    Network *net;
    PipelineResult *result;
    GuiButton buttons[BTN_COUNT];
} AppState;

AppState *gui_init(Network *net);
void gui_free(AppState *state);
int gui_load_file(AppState *state, char *path);
void gui_run(AppState *state);

#endif /* GUI_H */