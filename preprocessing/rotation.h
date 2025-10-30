#ifndef ROTATION_H
#define ROTATION_H

#include <SDL2/SDL.h>

// Rotate a surface by a given angle (in degrees)
SDL_Surface* rotate_surface(SDL_Surface *surface, double angle);

#endif // ROTATION_H
