#ifndef GRILLEDETECT_H
#define GRILLEDETECT_H

#include <SDL2/SDL.h>

// rectangle structure
typedef struct {
    int x;        // Position X (top left corner)
    int y;        // Position Y (top left corner)
    int width;  
    int height; 
    int found;    // 1 if detected, else 0
} Rectangle;

// detect grid position
Rectangle detect_grid(SDL_Surface *surface);

// detect word list (needs grid to exclude it)
Rectangle detect_word_list(SDL_Surface *surface, Rectangle grid);

// visualisation
void draw_rectangle(SDL_Surface *surface, Rectangle rect, Uint8 r, Uint8 g,
        Uint8 b);

#endif
