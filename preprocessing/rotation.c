#include "rotation.h"
#include <stdio.h>
#include <stdlib.h>
#include <err.h>

//absolute value
double abs_double(double x) {
    return (x < 0.0) ? -x : x;
}

//define PI
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Rotation of a SDL surface
SDL_Surface* rotate_surface(SDL_Surface *surface, double angle) {
    if (surface == NULL) {
        errx(EXIT_FAILURE, "Surface NULL in rotate_surface");
        return NULL;
    }

    // If angle = 0, return a copy of the surface
    if (abs_double(angle) < 0.01) {
        SDL_Surface *copy = SDL_ConvertSurface(surface, surface->format, 0);
        return copy;
    }

    // Convert angle in radians
    double rad = angle * M_PI / 180.0;
    double cos_a = cos(rad);
    double sin_a = sin(rad);

    int w = surface->w;
    int h = surface->h;

    // Calculate new dimensions after rotation with  rotation mathematical
    // formula
    int new_w = (int)(abs_double(w * cos_a) + abs_double(h * sin_a)) + 1;
    int new_h = (int)(abs_double(w * sin_a) + abs_double(h * cos_a)) + 1;

    // Create new surface
    SDL_Surface *rotated = SDL_CreateRGBSurfaceWithFormat(
    0,
    new_w,
    new_h,
    32,
    SDL_PIXELFORMAT_RGBA32
    );



    if (rotated == NULL) {
        errx(EXIT_FAILURE, "Error creation surface rotation");
        return NULL;
    }

    // fill with white for the background
    SDL_FillRect(rotated, NULL, SDL_MapRGBA(rotated->format, 255, 255, 255,
                255));

    // converted to format 32 bits
    SDL_Surface *src = SDL_ConvertSurfaceFormat(surface,
            SDL_PIXELFORMAT_RGBA32, 0);
    if (src == NULL) {
        errx(EXIT_FAILURE, "Error conversion format");
        SDL_FreeSurface(rotated);
        return NULL;
    }

    SDL_LockSurface(src); //memory lock
    SDL_LockSurface(rotated);

    Uint32 *src_pixels = (Uint32*)src->pixels;
    Uint32 *dst_pixels = (Uint32*)rotated->pixels;

    // find center of source
    int cx = w / 2;
    int cy = h / 2;

    // find center of destination
    int new_cx = new_w / 2;
    int new_cy = new_h / 2;

    // scan each pixel of destination
    for (int y = 0; y < new_h; y++) {
        for (int x = 0; x < new_w; x++) {
            //coordinates of the center of destination 
            int dx = x - new_cx;
            int dy = y - new_cy;

            // reverse rotation searching for source pixel
            int src_x = (int)(dx * cos_a + dy * sin_a + cx);
            int src_y = (int)(-dx * sin_a + dy * cos_a + cy);

            // Check that we are within the limits of the source image.
            if (src_x >= 0 && src_x < w && src_y >= 0 && src_y < h) {
                dst_pixels[y * new_w + x] = src_pixels[src_y * w + src_x];
            }
            // otherwise the pixel remains white
        }
    }

    SDL_UnlockSurface(rotated);
    SDL_UnlockSurface(src);
    SDL_FreeSurface(src);


    return rotated;
}
