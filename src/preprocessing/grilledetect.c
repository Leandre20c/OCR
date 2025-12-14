#include "preprocessing/grilledetect.h"
#include "preprocessing/grayscale.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

// internal tools

// this function grabs the raw color number of the pixel at x and y
static Uint32 get_pixel(SDL_Surface *surface, int x, int y) {
    int bpp = surface->format->BytesPerPixel;
    Uint8 *p = (Uint8 *)surface->pixels + y * surface->pitch + x * bpp;
    return *(Uint32 *)p;
}

// we look if the pixel is dark enough to be considered ink
static int is_black(SDL_Surface *surface, int x, int y) {
    Uint8 r, g, b, a;
    SDL_GetRGBA(get_pixel(surface, x, y), surface->format, &r, &g, &b, &a);
    // if red level is low it means it is dark
    return (r < 128);
}

// we take two boxes and make a big one that contains both
static Rectangle merge_rects(Rectangle r1, Rectangle r2) {
    Rectangle res = r1;
    // if one box is missing we just return the other
    if (!r2.found) return r1;
    if (!r1.found) return r2;

    // we find the limits to stretch the new box
    int min_x = (r1.x < r2.x) ? r1.x : r2.x;
    int min_y = (r1.y < r2.y) ? r1.y : r2.y;

    int r1_w = r1.x + r1.width;
    int r2_w = r2.x + r2.width;
    int max_x = (r1_w > r2_w) ? r1_w : r2_w;

    int r1_h = r1.y + r1.height;
    int r2_h = r2.y + r2.height;
    int max_y = (r1_h > r2_h) ? r1_h : r2_h;

    res.x = min_x;
    res.y = min_y;
    res.width = max_x - min_x;
    res.height = max_y - min_y;
    res.found = 1;
    return res;
}

// we check if two pieces are close enough to be glued together
// usually a grid is split in two if the line is thin
static int should_merge(Rectangle r1, Rectangle r2) {
    if (!r1.found || !r2.found) return 0;

    int r1_right = r1.x + r1.width;
    int r2_right = r2.x + r2.width;
    int r1_bottom = r1.y + r1.height;
    int r2_bottom = r2.y + r2.height;

    // calculate the gap between boxes
    int gap_x = 0;
    if (r2.x > r1_right) gap_x = r2.x - r1_right;
    else if (r1.x > r2_right) gap_x = r1.x - r2_right;

    int gap_y = 0;
    if (r2.y > r1_bottom) gap_y = r2.y - r1_bottom;
    else if (r1.y > r2_bottom) gap_y = r1.y - r2_bottom;

    int max_gap = 20;

    // if one box is above the other with small gap
    if (gap_x < max_gap && gap_y == 0) {
        int top = (r1.y > r2.y) ? r1.y : r2.y;
        int bot = (r1_bottom < r2_bottom) ? r1_bottom : r2_bottom;
        int overlap_y = bot - top;
        // if they share enough vertical space merge them
        if (overlap_y > (r1.height / 2)) return 1;
    }

    // if one box is next to the other with small gap
    if (gap_y < max_gap && gap_x == 0) {
        int left = (r1.x > r2.x) ? r1.x : r2.x;
        int right = (r1_right < r2_right) ? r1_right : r2_right;
        int overlap_x = right - left;
        // if they share enough horizontal space merge them
        if (overlap_x > (r1.width / 2)) return 1;
    }

    return 0;
}

// we make the black pixels fatter to connect letters or lines together
static SDL_Surface* dilate_surface(SDL_Surface *src, int size) {
    SDL_Surface *res = SDL_CreateRGBSurfaceWithFormat(0, src->w, src->h,
                                                      32, src->format->format);
    int w = src->w;
    int h = src->h;

    SDL_LockSurface(src);
    SDL_LockSurface(res);
    // start with a white image
    SDL_FillRect(res, NULL, SDL_MapRGBA(res->format, 255, 255, 255, 255));

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (is_black(src, x, y)) {
                // draw a square around every black pixel
                SDL_Rect r = {x - size, y - size,
                              size * 2 + 1, size * 2 + 1};
                SDL_FillRect(res, &r, SDL_MapRGBA(res->format, 0, 0, 0, 255));
            }
        }
    }

    SDL_UnlockSurface(res);
    SDL_UnlockSurface(src);
    return res;
}

// this is the big search to find the largest black shape
// we use a flood fill algorithm like the paint bucket tool
static Rectangle get_largest_blob(SDL_Surface *bin_img, Rectangle exclude) {
    int w = bin_img->w;
    int h = bin_img->h;
    int *visited = calloc(w * h, sizeof(int));
    Rectangle best_rect = {0, 0, 0, 0, 0};
    int max_area = 0;

    SDL_LockSurface(bin_img);
    int *queue_x = malloc(w * h * sizeof(int));
    int *queue_y = malloc(w * h * sizeof(int));

    // we check every 4th pixel to go faster
    for (int y = 0; y < h; y += 4) {
        for (int x = 0; x < w; x += 4) {

            if (is_black(bin_img, x, y) && !visited[y * w + x]) {

                // ignore if this pixel is inside the excluded area
                if (exclude.found &&
                    x >= exclude.x && x <= exclude.x + exclude.width &&
                    y >= exclude.y && y <= exclude.y + exclude.height) {
                    continue;
                }

                int min_x = x, max_x = x;
                int min_y = y, max_y = y;
                int count = 0;
                int head = 0, tail = 0;

                // add starting pixel to the list
                queue_x[tail] = x;
                queue_y[tail] = y;
                tail++;
                visited[y * w + x] = 1;

                // loop while there are pixels in the list
                while (head < tail) {
                    int cx = queue_x[head];
                    int cy = queue_y[head];
                    head++;

                    // update the box size
                    if (cx < min_x) min_x = cx;
                    if (cx > max_x) max_x = cx;
                    if (cy < min_y) min_y = cy;
                    if (cy > max_y) max_y = cy;
                    count++;

                    int dx[] = {1, -1, 0, 0};
                    int dy[] = {0, 0, 1, -1};

                    // check neighbors
                    for (int i = 0; i < 4; i++) {
                        int nx = cx + dx[i];
                        int ny = cy + dy[i];

                        if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                            if (!visited[ny * w + nx] &&
                                is_black(bin_img, nx, ny)) {
                                visited[ny * w + nx] = 1;
                                queue_x[tail] = nx;
                                queue_y[tail] = ny;
                                tail++;
                            }
                        }
                    }
                }

                // if this shape is the biggest we found so far we save it
                // we ignore small noise less than 200 pixels
                if (count > max_area && count > 200) {
                    max_area = count;
                    best_rect.x = min_x;
                    best_rect.y = min_y;
                    best_rect.width = max_x - min_x;
                    best_rect.height = max_y - min_y;
                    best_rect.found = 1;
                }
            }
        }
    }

    free(visited);
    free(queue_x);
    free(queue_y);
    SDL_UnlockSurface(bin_img);
    return best_rect;
}

// we shrink the box to stick exactly to the ink pixels
// the dilation makes the box too big so this fixes it
static Rectangle refine_bounds(SDL_Surface *original_bw, Rectangle rough) {
    if (!rough.found) return rough;

    int min_x = rough.x + rough.width;
    int max_x = rough.x;
    int min_y = rough.y + rough.height;
    int max_y = rough.y;

    SDL_LockSurface(original_bw);

    // we define the search area safely
    int startX = (rough.x < 0) ? 0 : rough.x;
    int startY = (rough.y < 0) ? 0 : rough.y;
    int endX = (rough.x + rough.width > original_bw->w) ?
               original_bw->w : rough.x + rough.width;
    int endY = (rough.y + rough.height > original_bw->h) ?
               original_bw->h : rough.y + rough.height;

    int found_pixel = 0;

    // scan the area to find real limits
    for (int y = startY; y < endY; y++) {
        for (int x = startX; x < endX; x++) {
            if (is_black(original_bw, x, y)) {
                if (x < min_x) min_x = x;
                if (x > max_x) max_x = x;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
                found_pixel = 1;
            }
        }
    }
    SDL_UnlockSurface(original_bw);

    if (!found_pixel) return rough;

    Rectangle refined;
    refined.x = min_x;
    refined.y = min_y;
    refined.width = (max_x - min_x) + 1;
    refined.height = (max_y - min_y) + 1;
    refined.found = 1;

    return refined;
}

// main functions

Rectangle detect_grid(SDL_Surface *surface) {
    // 1 prepare image
    // calculate automatic threshold to separate black and white
    Uint8 threshold = calculate_otsu_threshold(surface);
    Uint8 aggressive_threshold = (Uint8)(threshold * 0.75);
    if (aggressive_threshold < 40) aggressive_threshold = 40;

    SDL_Surface *bw = convert_to_bw(surface, aggressive_threshold);

    // 2 small dilation to connect grid lines
    SDL_Surface *morphed = dilate_surface(bw, 6);

    // 3 find the 3 biggest blobs in case the grid is split
    Rectangle exclude = {0,0,0,0,0};
    Rectangle blob1 = get_largest_blob(morphed, exclude);
    Rectangle blob2 = get_largest_blob(morphed, blob1);
    Rectangle exclude2 = merge_rects(blob1, blob2);
    Rectangle blob3 = get_largest_blob(morphed, exclude2);

    Rectangle final_grid = blob1;

    // 4 merge logic
    // we check if the pieces belong to the same grid
    if (should_merge(blob1, blob2)) {
        final_grid = merge_rects(final_grid, blob2);
        if (should_merge(final_grid, blob3)) {
            final_grid = merge_rects(final_grid, blob3);
        }
    } else if (should_merge(blob1, blob3)) {
        final_grid = merge_rects(final_grid, blob3);
    }

    // 5 shrink box to fit real ink
    Rectangle precise_grid = refine_bounds(bw, final_grid);

    // 6 add padding
    // we add a little margin around the grid
    if (precise_grid.found) {
        int pad = 2;
        precise_grid.x = (precise_grid.x > pad) ? precise_grid.x - pad : 0;
        precise_grid.y = (precise_grid.y > pad) ? precise_grid.y - pad : 0;
        precise_grid.width += pad * 2;
        precise_grid.height += pad * 2;
    }

    SDL_FreeSurface(bw);
    SDL_FreeSurface(morphed);

    return precise_grid;
}

Rectangle detect_word_list(SDL_Surface *surface, Rectangle grid_rect) {
    // 1 prepare image
    Uint8 threshold = calculate_otsu_threshold(surface);
    Uint8 aggressive_threshold = (Uint8)(threshold * 0.75);
    if (aggressive_threshold < 40) aggressive_threshold = 40;

    SDL_Surface *bw = convert_to_bw(surface, aggressive_threshold);

    // 2 erase grid
    // we paint white over the grid to ignore it
    if (grid_rect.found) {
        SDL_Rect erase_zone;
        int margin = 5;
        erase_zone.x = grid_rect.x - margin;
        erase_zone.y = grid_rect.y - margin;
        erase_zone.w = grid_rect.width + 2 * margin;
        erase_zone.h = grid_rect.height + 2 * margin;
        SDL_FillRect(bw, &erase_zone,
                     SDL_MapRGBA(bw->format, 255, 255, 255, 255));
    }

    // 3 big dilation
    // we make everything super fat to group the word list into one block
    SDL_Surface *morphed = dilate_surface(bw, 30);

    // 4 find largest blob which is now the list
    Rectangle rough_list = get_largest_blob(morphed, grid_rect);

    // 5 refine bounds to fit text
    Rectangle precise_list = refine_bounds(bw, rough_list);

    // 6 add padding
    if (precise_list.found) {
        // small padding for sides
        int pad_x = 6;
        precise_list.x = (precise_list.x > pad_x) ? precise_list.x - pad_x : 0;
        precise_list.width += pad_x * 2;
        
        // large padding for top and bottom
        int pad_y = 20; 
        precise_list.y = (precise_list.y > pad_y) ? precise_list.y - pad_y : 0;
        precise_list.height += pad_y * 2;
    }

    SDL_FreeSurface(bw);
    SDL_FreeSurface(morphed);

    return precise_list;
}
