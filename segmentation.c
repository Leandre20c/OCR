#include "segmentation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

P1Coordinates* load_coordinates(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        printf("Error: Cannot open %s\n", filename);
        return NULL;
    }
    
    P1Coordinates *coords = (P1Coordinates*)calloc(1, sizeof(P1Coordinates));
    char line[512];
    int mode = 0; // 0=none, 1=grid, 2=list
    int point_count = 0;
    int x_coords[4], y_coords[4];
    
    printf("Reading coordinates from: %s\n", filename);
    
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        
        // Skip comments and empty lines
        if (line[0] == '#' || line[0] == '\0') continue;
        
        // Trim leading spaces
        char *trimmed = line;
        while (*trimmed == ' ') trimmed++;
        if (*trimmed == '\0') continue;
        
        // Check for section headers
        if (strcmp(trimmed, "GRID") == 0) {
            mode = 1;
            point_count = 0;
            printf("  → Found GRID section\n");
            continue;
        }
        if (strcmp(trimmed, "WORD_LIST") == 0) {
            mode = 2;
            point_count = 0;
            printf("  → Found WORD_LIST section\n");
            continue;
        }
        
        // Parse coordinate pairs
        int x, y;
        if (sscanf(trimmed, "%d %d", &x, &y) == 2) {
            if (point_count < 4) {
                x_coords[point_count] = x;
                y_coords[point_count] = y;
                point_count++;
                
                // When we have 4 points, convert to x,y,w,h
                if (point_count == 4) {
                    int min_x = x_coords[0];
                    int max_x = x_coords[0];
                    int min_y = y_coords[0];
                    int max_y = y_coords[0];
                    
                    for (int i = 1; i < 4; i++) {
                        if (x_coords[i] < min_x) min_x = x_coords[i];
                        if (x_coords[i] > max_x) max_x = x_coords[i];
                        if (y_coords[i] < min_y) min_y = y_coords[i];
                        if (y_coords[i] > max_y) max_y = y_coords[i];
                    }
                    
                    if (mode == 1) {
                        coords->grid_x = min_x;
                        coords->grid_y = min_y;
                        coords->grid_w = max_x - min_x;
                        coords->grid_h = max_y - min_y;
                        printf("  → Grid: (%d,%d) %dx%d\n", 
                               coords->grid_x, coords->grid_y, 
                               coords->grid_w, coords->grid_h);
                    } else if (mode == 2) {
                        coords->list_x = min_x;
                        coords->list_y = min_y;
                        coords->list_w = max_x - min_x;
                        coords->list_h = max_y - min_y;
                        printf("  → List: (%d,%d) %dx%d\n", 
                               coords->list_x, coords->list_y, 
                               coords->list_w, coords->list_h);
                    }
                    
                    point_count = 0;
                }
            }
        }
    }
    
    fclose(f);
    
    if (coords->grid_w <= 0 || coords->grid_h <= 0) {
        printf("ERROR: Invalid grid coordinates!\n");
        free(coords);
        return NULL;
    }
    
    printf("✓ Coordinates loaded successfully!\n");
    return coords;
}

GridLines* detect_grid_lines(Image *binary_img) {
    int *h_projection = (int*)calloc(binary_img->height, sizeof(int));
    int *v_projection = (int*)calloc(binary_img->width, sizeof(int));
    
    for (int y = 0; y < binary_img->height; y++) {
        for (int x = 0; x < binary_img->width; x++) {
            if (binary_img->data[y * binary_img->width + x] == 0) {
                h_projection[y]++;
                v_projection[x]++;
            }
        }
    }
    
    int h_sum = 0, v_sum = 0;
    for (int i = 0; i < binary_img->height; i++) h_sum += h_projection[i];
    for (int i = 0; i < binary_img->width; i++) v_sum += v_projection[i];
    
    int h_threshold = (h_sum / binary_img->height) * 2;
    int v_threshold = (v_sum / binary_img->width) * 2;
    
    GridLines *lines = (GridLines*)malloc(sizeof(GridLines));
    lines->h_lines = (int*)malloc(MAX_GRID_SIZE * sizeof(int));
    lines->v_lines = (int*)malloc(MAX_GRID_SIZE * sizeof(int));
    lines->h_count = 0;
    lines->v_count = 0;
    
    int in_line = 0, start = 0;
    
    for (int i = 0; i < binary_img->height; i++) {
        if (h_projection[i] > h_threshold && !in_line) {
            start = i;
            in_line = 1;
        } else if (h_projection[i] <= h_threshold && in_line) {
            if (lines->h_count < MAX_GRID_SIZE) {
                lines->h_lines[lines->h_count++] = (start + i) / 2;
            }
            in_line = 0;
        }
    }
    
    in_line = 0;
    for (int i = 0; i < binary_img->width; i++) {
        if (v_projection[i] > v_threshold && !in_line) {
            start = i;
            in_line = 1;
        } else if (v_projection[i] <= v_threshold && in_line) {
            if (lines->v_count < MAX_GRID_SIZE) {
                lines->v_lines[lines->v_count++] = (start + i) / 2;
            }
            in_line = 0;
        }
    }
    
    free(h_projection);
    free(v_projection);
    
    printf("[Grid] Detected %d horizontal, %d vertical lines\n", 
           lines->h_count, lines->v_count);
    
    return lines;
}

static void flood_fill(uint8_t *visited, Image *img, int x, int y, 
                int *min_x, int *min_y, int *max_x, int *max_y) {
    if (x < 0 || x >= img->width || y < 0 || y >= img->height) return;
    if (visited[y * img->width + x]) return;
    if (img->data[y * img->width + x] != 0) return;
    
    visited[y * img->width + x] = 1;
    
    if (x < *min_x) *min_x = x;
    if (x > *max_x) *max_x = x;
    if (y < *min_y) *min_y = y;
    if (y > *max_y) *max_y = y;
    
    flood_fill(visited, img, x + 1, y, min_x, min_y, max_x, max_y);
    flood_fill(visited, img, x - 1, y, min_x, min_y, max_x, max_y);
    flood_fill(visited, img, x, y + 1, min_x, min_y, max_x, max_y);
    flood_fill(visited, img, x, y - 1, min_x, min_y, max_x, max_y);
}

Components* find_connected_components(Image *binary_img) {
    uint8_t *visited = (uint8_t*)calloc(binary_img->width * binary_img->height, 1);
    
    Components *comp = (Components*)malloc(sizeof(Components));
    comp->boxes = (BBox*)malloc(MAX_LETTERS * sizeof(BBox));
    comp->count = 0;
    
    for (int y = 0; y < binary_img->height; y++) {
        for (int x = 0; x < binary_img->width; x++) {
            if (!visited[y * binary_img->width + x] && 
                binary_img->data[y * binary_img->width + x] == 0) {
                
                int min_x = x, min_y = y, max_x = x, max_y = y;
                flood_fill(visited, binary_img, x, y, &min_x, &min_y, &max_x, &max_y);
                
                int w = max_x - min_x + 1;
                int h = max_y - min_y + 1;
                int area = w * h;
                
                if (area > 20 && area < 5000 && w > 3 && h > 3) {
                    if (comp->count < MAX_LETTERS) {
                        comp->boxes[comp->count].x = min_x;
                        comp->boxes[comp->count].y = min_y;
                        comp->boxes[comp->count].width = w;
                        comp->boxes[comp->count].height = h;
                        comp->count++;
                    }
                }
            }
        }
    }
    
    free(visited);
    return comp;
}

void extract_and_save_grid_cells(Image *grid_region, GridLines *lines, const char *output_dir) {
    char filepath[256];
    int cell_count = 0;
    
    printf("[Grid] Extracting cells...\n");
    
    // If grid lines not detected, divide uniformly (12x12 grid)
    if (lines->h_count < 2 || lines->v_count < 2) {
        printf("      No grid lines found, dividing uniformly into 12×12...\n");
        
        int grid_rows = 17;  // Typical word search grid
        int grid_cols = 17;
        
        // Try to detect actual grid size by checking aspect ratio
        float aspect = (float)grid_region->width / grid_region->height;
        if (aspect > 0.9 && aspect < 1.1) {
            // Square grid, check dimensions
            if (grid_region->width > 500) {
                grid_rows = grid_cols = 17;  // Large grid
            } else {
                grid_rows = grid_cols = 12;  // Standard grid
            }
        }
        
        printf("      Assuming %dx%d grid\n", grid_rows, grid_cols);
        
        float cell_w = (float)grid_region->width / grid_cols;
        float cell_h = (float)grid_region->height / grid_rows;
        
        for (int i = 0; i < grid_rows; i++) {
            for (int j = 0; j < grid_cols; j++) {
                int x1 = (int)(j * cell_w) + CELL_MARGIN;
                int y1 = (int)(i * cell_h) + CELL_MARGIN;
                int x2 = (int)((j + 1) * cell_w) - CELL_MARGIN;
                int y2 = (int)((i + 1) * cell_h) - CELL_MARGIN;
                
                if (x2 > x1 && y2 > y1) {
                    Image *cell = image_extract_region(grid_region, x1, y1, x2-x1, y2-y1);
                    Image *normalized = image_normalize(cell, TARGET_SIZE);
                    
                    sprintf(filepath, "%s/letter_grid_%03d.bmp", output_dir, cell_count);
                    image_save_bmp(filepath, normalized);
                    
                    image_free(cell);
                    image_free(normalized);
                    cell_count++;
                }
            }
        }
    } else {
        // Original method with detected lines
        for (int i = 0; i < lines->h_count - 1; i++) {
            for (int j = 0; j < lines->v_count - 1; j++) {
                int y1 = lines->h_lines[i] + CELL_MARGIN;
                int y2 = lines->h_lines[i + 1] - CELL_MARGIN;
                int x1 = lines->v_lines[j] + CELL_MARGIN;
                int x2 = lines->v_lines[j + 1] - CELL_MARGIN;
                
                if (x2 > x1 && y2 > y1) {
                    Image *cell = image_extract_region(grid_region, x1, y1, x2-x1, y2-y1);
                    Image *normalized = image_normalize(cell, TARGET_SIZE);
                    
                    sprintf(filepath, "%s/letter_grid_%03d.bmp", output_dir, cell_count);
                    image_save_bmp(filepath, normalized);
                    
                    image_free(cell);
                    image_free(normalized);
                    cell_count++;
                }
            }
        }
    }
    
    printf("[Grid] Saved %d cells\n", cell_count);
}

static int compare_boxes(const void *a, const void *b) {
    BBox *ba = (BBox*)a;
    BBox *bb = (BBox*)b;
    
    int line_a = ba->y / 50;
    int line_b = bb->y / 50;
    
    if (line_a != line_b) return line_a - line_b;
    return ba->x - bb->x;
}

void extract_and_save_letters(Image *list_region, Components *comp, const char *output_dir) {
    char filepath[256];
    
    printf("[List] Extracting letters...\n");
    
    qsort(comp->boxes, comp->count, sizeof(BBox), compare_boxes);
    
    for (int i = 0; i < comp->count; i++) {
        BBox box = comp->boxes[i];
        
        Image *letter = image_extract_region(list_region, box.x, box.y, box.width, box.height);
        Image *normalized = image_normalize(letter, TARGET_SIZE);
        
        sprintf(filepath, "%s/letter_list_%03d.bmp", output_dir, i);
        image_save_bmp(filepath, normalized);
        
        image_free(letter);
        image_free(normalized);
    }
    
    printf("[List] Saved %d letters\n", comp->count);
}

void free_grid_lines(GridLines *lines) {
    if (lines) {
        if (lines->h_lines) free(lines->h_lines);
        if (lines->v_lines) free(lines->v_lines);
        free(lines);
    }
}

void free_components(Components *comp) {
    if (comp) {
        if (comp->boxes) free(comp->boxes);
        free(comp);
    }
}



