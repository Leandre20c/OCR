#include "grid.h"
int grid_cell_width(const GridCoords *grid) {
    return (grid->x_end - grid->x_start + 5) / GRID_COLS;
}
int grid_cell_height(const GridCoords *grid) {
    return (grid->y_end - grid->y_start - 5) / GRID_ROWS;
}
void grid_get_default(GridCoords *grid) {
    // Valeurs lues depuis coordinates.txt ou fixées ici
    grid->x_start = 179 + 5;
    grid->y_start = 13 + 5;
    grid->x_end   = 782 - 8;
    grid->y_end   = 615 + 5;
}
