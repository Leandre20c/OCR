#ifndef FILTER_H
#define FILTER_H

#include <SDL2/SDL.h>

/*
 * Function: detect_noise_level
 * Checks the image to see how "messy" or grainy it is.
 */
double detect_noise_level(SDL_Surface *src);

/*
 * Function: smart_remove_noise
 * Cleans the image using a "Median Filter".
 */
SDL_Surface* smart_remove_noise(SDL_Surface *src);

/*
 * Function: apply_adaptive_threshold
 * Best for crumpled paper. Creates a clean Black & White image.
 */
SDL_Surface* apply_adaptive_threshold(SDL_Surface *src, int windowSize,
                                      int constantC);

#endif
