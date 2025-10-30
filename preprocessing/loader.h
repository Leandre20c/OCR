#ifndef LOADER_H
#define LOADER_H

#include <SDL2/SDL.h>

// load the image from directory
SDL_Surface* load_image(const char *path);

// save surface from png
int save_image(const char *path, SDL_Surface *surface);

#endif
