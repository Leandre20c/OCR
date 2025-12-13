#ifndef IMAGE_UTILS_H
#define IMAGE_UTILS_H
#include <SDL2/SDL.h>

void crop_and_save_letter(SDL_Surface *src, int x, int y, 
                          int cell_w, int cell_h, int out_size, 
                          int row, int col);

#endif
