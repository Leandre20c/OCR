#ifndef SEGMENTATION_H
#define SEGMENTATION_H

#include "image.h"

#define MAX_GRID_SIZE 20
#define MAX_LETTERS 500
#define TARGET_SIZE 28
#define CELL_MARGIN 2

typedef struct {
    int x, y, width, height;
} BBox;

typedef struct {
    int *h_lines;
    int h_count;
    int *v_lines;
    int v_count;
} GridLines;

typedef struct {
    BBox *boxes;
    int count;
} Components;

typedef struct {
    int grid_x, grid_y, grid_w, grid_h;
    int list_x, list_y, list_w, list_h;
} P1Coordinates;

P1Coordinates* load_coordinates(const char *filename);
GridLines* detect_grid_lines(Image *binary_img);
Components* find_connected_components(Image *binary_img);
void extract_and_save_grid_cells(Image *grid_region, GridLines *lines, const char *output_dir);
void extract_and_save_letters(Image *list_region, Components *comp, const char *output_dir);
void free_grid_lines(GridLines *lines);
void free_components(Components *comp);

#endif

