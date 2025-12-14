#include "preprocessing/loader.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <err.h>

// load the image
SDL_Surface* load_image(const char *path) {
    if (path == NULL) {
        errx(EXIT_FAILURE, "Error: path NULL");
        return NULL;
    }

    // Initialize sdl_image
    static int img_initialized = 0;
    if (!img_initialized) {
        int flags = IMG_INIT_PNG | IMG_INIT_JPG;
        if (!(IMG_Init(flags) & flags)) {
            errx(EXIT_FAILURE, "Erreur IMG_Init");
            return NULL;
        }
        img_initialized = 1;
    }

    // load
    SDL_Surface *surface = IMG_Load(path);
    if (surface == NULL) {
        errx(EXIT_FAILURE, "Error loading image");
        return NULL;
    }

    return surface;
}


//save the png
int save_image(const char *path, SDL_Surface *surface) {
    if (path == NULL || surface == NULL) {
        errx(EXIT_FAILURE, "Error: path or surface NULL");
        return -1;
    }

    //convert in png
    if (IMG_SavePNG(surface, path) != 0) {
        errx(EXIT_FAILURE, "Error save");
        return -1;
    }

    return 0;
}
