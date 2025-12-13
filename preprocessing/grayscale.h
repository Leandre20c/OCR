#ifndef GRAYSCALE_H
#define GRAYSCALE_H

#include <SDL2/SDL.h>

// Convert in grayscale
SDL_Surface* convert_to_grayscale(SDL_Surface *surface);

// Convert in black and white threshold
SDL_Surface* convert_to_bw(SDL_Surface *grayscale, Uint8 threshold);

// Calculate optimal threshold (Otsu method)
Uint8 calculate_otsu_threshold(SDL_Surface *grayscale);

#endif
