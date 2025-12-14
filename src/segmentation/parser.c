#include "segmentation/parser.h"

// Helper: Convert 4 points in a Bounding Box (x, y, w, h)
BBox corners_to_bbox(int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4) {
        int min_x = x1; if(x2 < min_x) min_x = x2; if(x3 < min_x) min_x = x3; if(x4 < min_x) min_x = x4;
    int max_x = x1; if(x2 > max_x) max_x = x2; if(x3 > max_x) max_x = x3; if(x4 > max_x) max_x = x4;
    
    int min_y = y1; if(y2 < min_y) min_y = y2; if(y3 < min_y) min_y = y3; if(y4 < min_y) min_y = y4;
    int max_y = y1; if(y2 > max_y) max_y = y2; if(y3 > max_y) max_y = y3; if(y4 > max_y) max_y = y4;

    BBox box;
    box.x = min_x;
    box.y = min_y;
    box.width = max_x - min_x;
    box.height = max_y - min_y;
    return box;
}

Coordinates* parse_coordinates_file(const char *filepath) {
    FILE *f = fopen(filepath, "r");
    if (!f) {
        fprintf(stderr, "Error: Cannot open coordinates file %s\n", filepath);
        return NULL;
    }

    Coordinates *coords = malloc(sizeof(Coordinates));
    char line[128];
    int corners[8]; // x1, y1, x2, y2, x3, y3, x4, y4

    while (fscanf(f, "%s", line) != EOF) {
        if (strcmp(line, "GRID") == 0) {
            for(int i=0; i<8; i++) {
                if(fscanf(f, "%d", &corners[i]) != 1) break;
            }
            coords->grid_zone = corners_to_bbox(
                corners[0], corners[1], corners[2], corners[3],
                corners[4], corners[5], corners[6], corners[7]
            );
        }
        else if (strcmp(line, "WORD_LIST") == 0) {
        
             for(int i=0; i<8; i++) {
                if(fscanf(f, "%d", &corners[i]) != 1) break;
            }
            coords->list_zone = corners_to_bbox(
                corners[0], corners[1], corners[2], corners[3],
                corners[4], corners[5], corners[6], corners[7]
            );
        }
    }
    
    fclose(f);
    return coords;
}
