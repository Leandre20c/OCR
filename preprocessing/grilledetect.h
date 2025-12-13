#ifndef GRILLEDETECT_H
#define GRILLEDETECT_H

#include <SDL2/SDL.h>

/*
 * Structure: Rectangle
 * Represents a box on the image.
 * x, y: Top-left corner position.
 * width, height: Size of the box.
 * found: 1 if we found something, 0 if empty.
 */
typedef struct {
    int x;
    int y;
    int width;
    int height;
    int found; 
} Rectangle;

/*
 * Function: detect_grid
 * Finds the main puzzle grid in the image.
 * Strategy:
 * The grid is usually the biggest block of text.
 */
Rectangle detect_grid(SDL_Surface *surface);

/*
 * Function: detect_word_list
 * Finds the list of words to search for.
 * Strategy:
 * 1. We take the image and erase the grid (we paint it white).
 * 2. We look for the biggest remaining block of text.
 * Note: You must find the 'grid_rect' first before calling this.
 */
Rectangle detect_word_list(SDL_Surface *surface, Rectangle grid_rect);

#endif
