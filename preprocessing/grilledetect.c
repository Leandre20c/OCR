#include "grilledetect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <err.h>
#include <math.h>

/* Apply binary thresholding to grayscale image
 * Converts image to black/white to prepare for contour detection
 * Pixels darker than threshold become white (text/lines)
 * Pixels lighter than threshold become black (background)
 */
static SDL_Surface* apply_threshold(SDL_Surface *surface, int threshold) {
    /* Create output surface with same dimensions */
    SDL_Surface *result = SDL_CreateRGBSurfaceWithFormat(0, 
            surface->w, surface->h, 32, SDL_PIXELFORMAT_RGBA32);
    if (result == NULL) {
        errx(EXIT_FAILURE, "Error creating threshold surface");
    }

    /* Convert input to RGBA32 format for consistent pixel access */
    SDL_Surface *src = SDL_ConvertSurfaceFormat(surface, 
            SDL_PIXELFORMAT_RGBA32, 0);
    if (src == NULL) {
        SDL_FreeSurface(result);
        errx(EXIT_FAILURE, "Error converting surface format");
    }

    SDL_LockSurface(src);
    SDL_LockSurface(result);

    Uint32 *src_pixels = (Uint32*)src->pixels;
    Uint32 *res_pixels = (Uint32*)result->pixels;

    /* Apply threshold: pixel < threshold -> white, else -> black */
    for (int y = 0; y < src->h; y++) {
        for (int x = 0; x < src->w; x++) {
            Uint8 r, g, b, a;
            SDL_GetRGBA(src_pixels[y * src->w + x], src->format, 
                    &r, &g, &b, &a);
            
            /* If pixel is darker than threshold, make it white */
            /* (we want text/lines to be white for contour detection) */
            Uint8 val = (r < threshold) ? 255 : 0;
            res_pixels[y * result->w + x] = SDL_MapRGBA(
                    result->format, val, val, val, 255);
        }
    }

    SDL_UnlockSurface(src);
    SDL_UnlockSurface(result);
    SDL_FreeSurface(src);

    return result;
}

/* Structure to represent a contour (bounding box) */
typedef struct {
    int min_x, min_y;   /* Bounding box top-left */
    int max_x, max_y;   /* Bounding box bottom-right */
    int area;           /* Number of pixels in region */
} Contour;

/* Find contours using flood fill algorithm
 * Scans image for white pixels and groups connected ones
 * Returns array of contours sorted by area (largest first)
 */
static Contour* find_contours(SDL_Surface *binary, int *contour_count) {
    *contour_count = 0;
    
    /* Allocate array for up to 100 contours */
    Contour *contours = calloc(100, sizeof(Contour));
    if (contours == NULL) {
        errx(EXIT_FAILURE, "Error allocating contours");
    }

    /* Track visited pixels to avoid re-processing */
    int *visited = calloc(binary->w * binary->h, sizeof(int));
    if (visited == NULL) {
        free(contours);
        errx(EXIT_FAILURE, "Error allocating visited array");
    }

    SDL_LockSurface(binary);
    Uint32 *pixels = (Uint32*)binary->pixels;

    /* Scan entire image for white pixels (potential contour starts) */
    for (int y = 0; y < binary->h; y++) {
        for (int x = 0; x < binary->w; x++) {
            int idx = y * binary->w + x;
            
            /* Skip if already visited */
            if (visited[idx]) continue;

            /* Get pixel value */
            Uint8 r, g, b, a;
            SDL_GetRGBA(pixels[idx], binary->format, &r, &g, &b, &a);
            
            /* Skip if black pixel (background) */
            if (r < 128) continue;

            /* Found a white pixel - start flood fill to find contour */
            /* Allocate stack for flood fill (worst case: entire image) */
            int *stack_x = malloc(binary->w * binary->h * sizeof(int));
            int *stack_y = malloc(binary->w * binary->h * sizeof(int));
            int stack_size = 0;

            /* Push initial pixel */
            stack_x[stack_size] = x;
            stack_y[stack_size] = y;
            stack_size++;

            /* Track bounding box */
            int min_x = x, max_x = x, min_y = y, max_y = y;
            int area = 0;

            /* Flood fill to find all connected white pixels */
            while (stack_size > 0) {
                /* Pop from stack */
                stack_size--;
                int cx = stack_x[stack_size];
                int cy = stack_y[stack_size];
                int cidx = cy * binary->w + cx;

                /* Check bounds */
                if (cx < 0 || cx >= binary->w || 
                        cy < 0 || cy >= binary->h) continue;
                
                /* Skip if already visited */
                if (visited[cidx]) continue;

                /* Check if white pixel */
                SDL_GetRGBA(pixels[cidx], binary->format, 
                        &r, &g, &b, &a);
                if (r < 128) continue;

                /* Mark as visited */
                visited[cidx] = 1;
                area++;

                /* Update bounding box */
                if (cx < min_x) min_x = cx;
                if (cx > max_x) max_x = cx;
                if (cy < min_y) min_y = cy;
                if (cy > max_y) max_y = cy;

                /* Add 4-connected neighbors to stack */
                if (cx > 0) {
                    stack_x[stack_size] = cx - 1;
                    stack_y[stack_size] = cy;
                    stack_size++;
                }
                if (cx < binary->w - 1) {
                    stack_x[stack_size] = cx + 1;
                    stack_y[stack_size] = cy;
                    stack_size++;
                }
                if (cy > 0) {
                    stack_x[stack_size] = cx;
                    stack_y[stack_size] = cy - 1;
                    stack_size++;
                }
                if (cy < binary->h - 1) {
                    stack_x[stack_size] = cx;
                    stack_y[stack_size] = cy + 1;
                    stack_size++;
                }
            }

            free(stack_x);
            free(stack_y);

            /* Save contour if it's significant (not just noise) */
            int width = max_x - min_x;
            int height = max_y - min_y;
            
            /* Filter: must be at least 30x30 pixels and have area > 500 */
            if (width > 30 && height > 30 && area > 500) {
                contours[*contour_count].min_x = min_x;
                contours[*contour_count].min_y = min_y;
                contours[*contour_count].max_x = max_x;
                contours[*contour_count].max_y = max_y;
                contours[*contour_count].area = area;
                (*contour_count)++;
                
                /* Stop if we've found too many contours */
                if (*contour_count >= 100) break;
            }
        }
        if (*contour_count >= 100) break;
    }

    SDL_UnlockSurface(binary);
    free(visited);

    /* Sort contours by area (largest first) */
    for (int i = 0; i < *contour_count - 1; i++) {
        for (int j = i + 1; j < *contour_count; j++) {
            if (contours[j].area > contours[i].area) {
                /* Swap */
                Contour temp = contours[i];
                contours[i] = contours[j];
                contours[j] = temp;
            }
        }
    }

    return contours;
}

/* Detect grid by finding most square contour
 * Strategy: grid is typically square (width ~= height)
 * Uses OpenCV-style contour detection with flood fill
 */
Rectangle detect_grid(SDL_Surface *surface) {
    Rectangle grid = {0, 0, 0, 0, 0};

    if (surface == NULL) {
        errx(EXIT_FAILURE, "Surface NULL in detect_grid");
    }

    printf("\n=== GRID DETECTION (Contour-based) ===\n");

    /* Step 1: Apply binary threshold */
    /* Use threshold of 200 to catch gray text/lines */
    SDL_Surface *binary = apply_threshold(surface, 200);
    printf("Binary threshold applied\n");

    /* Step 2: Find all contours */
    int contour_count = 0;
    Contour *contours = find_contours(binary, &contour_count);
    printf("Found %d contours\n", contour_count);

    /* Step 3: Find most square contour */
    double best_square_score = 999999;
    int best_idx = -1;

    for (int i = 0; i < contour_count; i++) {
        int width = contours[i].max_x - contours[i].min_x;
        int height = contours[i].max_y - contours[i].min_y;
        
        /* Calculate aspect ratio (how square it is) */
        /* Perfect square has ratio = 1.0 */
        double ratio = (double)width / (double)height;
        double square_score = fabs(1.0 - ratio);

        /* Require minimum size (20% of image smallest dimension) */
        int min_size = (int)(fmin(surface->w, surface->h) * 0.2);
        
        if (width > min_size && height > min_size) {
            printf("Contour %d: (%d,%d)-(%d,%d) w=%d h=%d r=%.2f\n",
                    i, contours[i].min_x, contours[i].min_y,
                    contours[i].max_x, contours[i].max_y,
                    width, height, ratio);
            
            /* Accept if ratio is close to 1.0 (square) */
            if (square_score < best_square_score && 
                    square_score < 0.4) {
                best_square_score = square_score;
                best_idx = i;
            }
        }
    }

    /* Step 4: Set grid rectangle if found */
    if (best_idx >= 0) {
        /* Add small margin to ensure full grid is captured */
        int margin = 5;
        
        int new_x = (contours[best_idx].min_x - margin > 0) ? 
                contours[best_idx].min_x - margin : 0;
        int new_y = (contours[best_idx].min_y - margin > 0) ? 
                contours[best_idx].min_y - margin : 0;
        int new_max_x = (contours[best_idx].max_x + margin < surface->w) ? 
                contours[best_idx].max_x + margin : surface->w - 1;
        int new_max_y = (contours[best_idx].max_y + margin < surface->h) ? 
                contours[best_idx].max_y + margin : surface->h - 1;
        
        grid.x = new_x;
        grid.y = new_y;
        grid.width = new_max_x - new_x;
        grid.height = new_max_y - new_y;
        grid.found = 1;

        printf("GRID detected:\n");
        printf("Position: (x=%d, y=%d)\n", grid.x, grid.y);
        printf("Size: width=%d, height=%d\n", grid.width, grid.height);
        printf("Ratio: %.2f\n", (double)grid.width / grid.height);
    } else {
        printf("GRID not detected\n");
    }

    /* Cleanup */
    free(contours);
    SDL_FreeSurface(binary);

    return grid;
}

/* Detect word list - search in all 4 regions around grid
 * Strategy: check LEFT, RIGHT, TOP, BOTTOM of grid
 * Find region with most vertical text density
 */
Rectangle detect_word_list(SDL_Surface *surface, Rectangle grid) {
    Rectangle word_list = {0, 0, 0, 0, 0};

    if (surface == NULL) {
        errx(EXIT_FAILURE, "Surface NULL in detect_word_list");
    }

    printf("\n=== WORD LIST DETECTION (4 zones) ===\n");

    /* Lower threshold for word list */
    SDL_Surface *binary = apply_threshold(surface, 180);
    printf("Threshold applied\n");

    SDL_LockSurface(binary);
    Uint32 *pixels = (Uint32*)binary->pixels;

    /* Define 4 search zones around grid */
    typedef struct {
        int x_start, x_end;
        int y_start, y_end;
        const char *name;
    } Zone;

    Zone zones[4];
    int zone_count = 0;

    /* LEFT zone */
    if (grid.found && grid.x > 50) {
        zones[zone_count].x_start = 0;
        zones[zone_count].x_end = grid.x - 5;
        zones[zone_count].y_start = 0;
        zones[zone_count].y_end = binary->h;
        zones[zone_count].name = "LEFT";
        zone_count++;
    }

    /* RIGHT zone */
    if (grid.found && grid.x + grid.width < binary->w - 50) {
        zones[zone_count].x_start = grid.x + grid.width + 5;
        zones[zone_count].x_end = binary->w;
        zones[zone_count].y_start = 0;
        zones[zone_count].y_end = binary->h;
        zones[zone_count].name = "RIGHT";
        zone_count++;
    }

    /* TOP zone */
    if (grid.found && grid.y > 50) {
        zones[zone_count].x_start = 0;
        zones[zone_count].x_end = binary->w;
        zones[zone_count].y_start = 0;
        zones[zone_count].y_end = grid.y - 5;
        zones[zone_count].name = "TOP";
        zone_count++;
    }

    /* BOTTOM zone */
    if (grid.found && grid.y + grid.height < binary->h - 50) {
        zones[zone_count].x_start = 0;
        zones[zone_count].x_end = binary->w;
        zones[zone_count].y_start = grid.y + grid.height + 5;
        zones[zone_count].y_end = binary->h;
        zones[zone_count].name = "BOTTOM";
        zone_count++;
    }

    /* If no grid found, search entire left third */
    if (!grid.found) {
        zones[0].x_start = 0;
        zones[0].x_end = binary->w / 3;
        zones[0].y_start = 0;
        zones[0].y_end = binary->h;
        zones[0].name = "LEFT (no grid)";
        zone_count = 1;
    }

    printf("Searching %d zones\n", zone_count);

    /* Find best zone with most text */
    int best_zone = -1;
    int best_density = 0;
    Rectangle best_rect[4] = {0};

    for (int z = 0; z < zone_count; z++) {
        printf("\nChecking %s zone: x[%d-%d] y[%d-%d]\n",
                zones[z].name,
                zones[z].x_start, zones[z].x_end,
                zones[z].y_start, zones[z].y_end);

        int left_edge = -1;
        int right_edge = -1;

        /* Step 1: Find leftmost column with text */
        for (int x = zones[z].x_start; x < zones[z].x_end; x++) {
            int white_count = 0;
            for (int y = zones[z].y_start; y < zones[z].y_end; y++) {
                Uint8 r, g, b, a;
                SDL_GetRGBA(pixels[y * binary->w + x], 
                        binary->format, &r, &g, &b, &a);
                if (r >= 128) white_count++;
            }
            int zone_height = zones[z].y_end - zones[z].y_start;
            if (white_count > zone_height / 20) {
                left_edge = x;
                break; /* Found leftmost, stop */
            }
        }

        /* Step 2: Extend rightward to capture ALL text */
        /* Keep extending right as long as we find ANY text */
        if (left_edge != -1) {
            right_edge = left_edge;
            
            /* Extend rightward - keep going if we find text */
            for (int x = left_edge; x < zones[z].x_end; x++) {
                int white_count = 0;
                for (int y = zones[z].y_start; y < zones[z].y_end; y++) {
                    Uint8 r, g, b, a;
                    SDL_GetRGBA(pixels[y * binary->w + x], 
                            binary->format, &r, &g, &b, &a);
                    if (r >= 128) white_count++;
                }
                /* Column has text if >3% white pixels (more lenient) */
                int zone_height = zones[z].y_end - zones[z].y_start;
                if (white_count > zone_height / 33) {
                    right_edge = x;
                }
            }
            
            /* Step 3: Look ahead for isolated letters */
            /* Extend up to 50 more pixels to catch stray text */
            int max_gap = 50;
            int last_text_col = right_edge;
            
            for (int x = right_edge + 1; 
                    x < zones[z].x_end && (x - last_text_col) < max_gap; 
                    x++) {
                int white_count = 0;
                for (int y = zones[z].y_start; y < zones[z].y_end; y++) {
                    Uint8 r, g, b, a;
                    SDL_GetRGBA(pixels[y * binary->w + x], 
                            binary->format, &r, &g, &b, &a);
                    if (r >= 128) white_count++;
                }
                int zone_height = zones[z].y_end - zones[z].y_start;
                if (white_count > zone_height / 40) {
                    right_edge = x;
                    last_text_col = x; /* Reset gap */
                }
            }
        }

        if (left_edge == -1 || right_edge == -1) {
            printf("  No text found in %s zone\n", zones[z].name);
            continue;
        }

        /* Find vertical extent of text */
        int top_edge = -1;
        int bottom_edge = -1;

        for (int y = zones[z].y_start; y < zones[z].y_end; y++) {
            int white_count = 0;
            for (int x = left_edge; x <= right_edge; x++) {
                Uint8 r, g, b, a;
                SDL_GetRGBA(pixels[y * binary->w + x], 
                        binary->format, &r, &g, &b, &a);
                if (r >= 128) white_count++;
            }
            /* Row has text if >10% white pixels */
            if (white_count > (right_edge - left_edge) / 10) {
                if (top_edge == -1) top_edge = y;
                bottom_edge = y;
            }
        }

        if (top_edge == -1 || bottom_edge == -1) {
            printf("  No vertical text in %s zone\n", zones[z].name);
            continue;
        }

        /* Calculate text density (white pixels / area) */
        int area = (right_edge - left_edge) * (bottom_edge - top_edge);
        int white_pixels = 0;
        for (int y = top_edge; y <= bottom_edge; y++) {
            for (int x = left_edge; x <= right_edge; x++) {
                Uint8 r, g, b, a;
                SDL_GetRGBA(pixels[y * binary->w + x], 
                        binary->format, &r, &g, &b, &a);
                if (r >= 128) white_pixels++;
            }
        }

        int density = (area > 0) ? (white_pixels * 100 / area) : 0;

        printf("  %s: x[%d-%d] y[%d-%d] density=%d%%\n",
                zones[z].name, left_edge, right_edge,
                top_edge, bottom_edge, density);

        /* Add generous margins to capture all letters */
        int h_margin = (right_edge - left_edge) / 10; /* 10% horizontal */
        int v_margin = 20; /* Fixed 20px vertical */
        
        int new_left = (left_edge - h_margin > zones[z].x_start) ? 
                left_edge - h_margin : zones[z].x_start;
        int new_right = (right_edge + h_margin < zones[z].x_end) ? 
                right_edge + h_margin : zones[z].x_end - 1;
        int new_top = (top_edge - v_margin > zones[z].y_start) ? 
                top_edge - v_margin : zones[z].y_start;
        int new_bottom = (bottom_edge + v_margin < zones[z].y_end) ? 
                bottom_edge + v_margin : zones[z].y_end - 1;

        /* Save this candidate with margins */
        best_rect[z].x = new_left;
        best_rect[z].y = new_top;
        best_rect[z].width = new_right - new_left;
        best_rect[z].height = new_bottom - new_top;
        best_rect[z].found = 1;

        /* Keep track of best zone */
        if (density > best_density) {
            best_density = density;
            best_zone = z;
        }
    }

    /* Select best zone */
    if (best_zone >= 0 && best_density > 5) {
        word_list = best_rect[best_zone];

        printf("\nWORD LIST detected in %s zone:\n", 
                zones[best_zone].name);
        printf("Position: (x=%d, y=%d)\n", 
                word_list.x, word_list.y);
        printf("Size: width=%d, height=%d\n", 
                word_list.width, word_list.height);
        printf("Density: %d%%\n", best_density);
    } else {
        printf("\nWORD LIST not detected (no zone with density > 5%%)\n");
    }

    SDL_UnlockSurface(binary);
    SDL_FreeSurface(binary);

    return word_list;
}

/* Draw rectangle on image for visualization
 * Used to display detection results to user
 */
void draw_rectangle(SDL_Surface *surface, Rectangle rect, 
        Uint8 r, Uint8 g, Uint8 b) {
    if (surface == NULL || rect.found == 0) {
        return;
    }

    SDL_Surface *dst = SDL_ConvertSurfaceFormat(surface, 
            SDL_PIXELFORMAT_RGBA32, 0);
    if (dst == NULL) {
        return;
    }

    SDL_LockSurface(dst);
    Uint32 *pixels = (Uint32*)dst->pixels;
    
    Uint32 color = SDL_MapRGBA(dst->format, r, g, b, 255);
    int thickness = 5;

    /* Draw horizontal lines (top and bottom) */
    for (int t = 0; t < thickness; t++) {
        for (int x = rect.x; x < rect.x + rect.width && 
                x < dst->w; x++) {
            /* Top line */
            if (rect.y + t >= 0 && rect.y + t < dst->h) {
                pixels[(rect.y + t) * dst->w + x] = color;
            }
            /* Bottom line */
            if (rect.y + rect.height - t >= 0 &&
                    rect.y + rect.height - t < dst->h) {
                pixels[(rect.y + rect.height - t) * dst->w + x] = 
                        color;
            }
        }
        
        /* Draw vertical lines (left and right) */
        for (int y = rect.y; y < rect.y + rect.height && 
                y < dst->h; y++) {
            /* Left line */
            if (rect.x + t >= 0 && rect.x + t < dst->w) {
                pixels[y * dst->w + (rect.x + t)] = color;
            }
            /* Right line */
            if (rect.x + rect.width - t >= 0 &&
                    rect.x + rect.width - t < dst->w) {
                pixels[y * dst->w + (rect.x + rect.width - t)] = 
                        color;
            }
        }
    }

    SDL_UnlockSurface(dst);
    SDL_BlitSurface(dst, NULL, surface, NULL);
    SDL_FreeSurface(dst);
}
