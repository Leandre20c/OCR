#ifndef GRID_H
#define GRID_H
#define GRID_ROWS 17
#define GRID_COLS 17
typedef struct {
    int x_start;
    int y_start;
    int x_end;
    int y_end;
} GridCoords;
/**
 * Calcule la largeur d'une cellule (case) de la grille.
 */
int grid_cell_width(const GridCoords *grid);
/**
 * Calcule la hauteur d'une cellule (case) de la grille.
 */
int grid_cell_height(const GridCoords *grid);
/**
 * Remplit la structure GridCoords avec les coordonnées de la grille.
 * x/y de départ et de fin sont issus de coordinates.txt (exemple: 179, 13, 782, 615)
 */
void grid_get_default(GridCoords *grid);
#endif
