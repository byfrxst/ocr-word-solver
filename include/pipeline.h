#ifndef PIPELINE_H
#define PIPELINE_H

#include "preprocessing.h"
#include "segmentation.h"
#include "network.h"
#include "solver.h"

/* Result of searching one word from the detected word list */
typedef struct
{
    int found;
    int x0;
    int y0;
    int x1;
    int y1;
} WordResult;

/* Complete output of the OCR + MLP + Solver pipeline */
typedef struct
{
    Layout *layout;
    SolvedData *data;
    WordResult *results;
    int result_count;
} PipelineResult;


//convert neural network output class index to uppercase ASCII character
char class_to_char(Network *net, int cls);

//extract one box from binary image, predict its char, and free temp image
char recognize_box(BinaryImage *binary, Box box, Network *net);

//allocate and fill SolvedData from segmented layout and neural network
SolvedData *build_solved_data(BinaryImage *binary,Layout *layout, Network *net);


/*
Runs preprocessing (grayscale, Otsu binarization) and segmentation on a copy
of 'src_surface' so the original colored surface stays intact for display.
Stores the intermediate binary image in '*out_binary' if non-NULL.
Returns detected Layout on success, or NULL on error.
*/
Layout *pipeline_detect_from_surface(struct SDL_Surface *src_surface,
                                    BinaryImage **out_binary);

/*
Builds SolvedData from 'binary' and 'layout' using 'net' to recognize each
character of the grid and word list, then solves every word.
Returns allocated PipelineResult on success, or NULL on error.
*/
PipelineResult *pipeline_solve_layout(const BinaryImage *binary,
                                      Layout *layout, Network *net);

/*
End-to-end helper: takes an SDL_Surface and a loaded Network, runs
preprocessing, segmentation, character prediction, and word search.
Returns allocated PipelineResult on success, or NULL on error.
*/
PipelineResult *pipeline_run(struct SDL_Surface *src_surface, Network *net);

/*
Frees all memory owned by PipelineResult (layout, solved data, and results).
*/
void free_pipeline_result(PipelineResult *res);

#endif /* PIPELINE_H */