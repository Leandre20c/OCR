#include "segmentation/grid.h"

GridConfig init_grid_config(int rows, int cols, BBox grid_zone, BBox list_zone) { 
    GridConfig cfg;
    cfg.rows = rows;
    cfg.cols = cols;
    cfg.zone = grid_zone;
    cfg.list_zone = list_zone; 
    
    if (cols > 0) cfg.cell_width = grid_zone.width / cols;
    else cfg.cell_width = 0;

    if (rows > 0) cfg.cell_height = grid_zone.height / rows;
    else cfg.cell_height = 0;

    return cfg;
}


BBox grid_get_cell_bbox(const GridConfig *grid, int row, int col) {
    BBox cell;
    cell.x = grid->zone.x + (col * grid->cell_width);
    cell.y = grid->zone.y + (row * grid->cell_height);
    cell.width = grid->cell_width;
    cell.height = grid->cell_height;
    
    return cell;
}

void grid_get_cell_label(int row, int col, char *buffer) {
    // Format: Row (Lettres) + Col (Chiffres) -> A1, B12, AA1...
    
    char row_str[4] = "";
    if (row < 26) {
        sprintf(row_str, "%c", 'A' + row);
    } else {
        int first = (row / 26) - 1;
        int second = row % 26;
        sprintf(row_str, "%c%c", 'A' + first, 'A' + second);
    }
    sprintf(buffer, "%s%d", row_str, col + 1);
}
