#include "preprocessing/contrast.h"
#include <stdlib.h>
#include <math.h>
#include <err.h>

/*
 * Function: clamp
 * It ensures that a number stays between 0 and 255.
 * If 'v' is too low, it becomes 0. If 'v' is too high, it becomes 255.
 */
static Uint8 clamp(double v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (Uint8)v;
}

SDL_Surface* adjust_contrast(SDL_Surface *surface, double factor, int offset) {
    // 1. Safety check: make sure the image exists.
    if (!surface) return NULL;

    // 2. Create a copy of the image in a format easier to modify.
    SDL_Surface *res = SDL_ConvertSurfaceFormat(surface,
                                                SDL_PIXELFORMAT_RGBA32, 0);
    if (!res) return NULL;

    // 3. Lock the images. 
    SDL_LockSurface(surface);
    SDL_LockSurface(res);

    Uint32 *src = (Uint32*)surface->pixels;
    Uint32 *dst = (Uint32*)res->pixels;
    int len = surface->w * surface->h;

    // 4. Loop through every single pixel in the image.
    for (int i = 0; i < len; i++) {
        Uint8 r, g, b, a;
        
        // Get the color of the current pixel.
        SDL_GetRGBA(src[i], surface->format, &r, &g, &b, &a);
        
        // 5. Apply the contrast formula.
        // We use the red channel ('r') as the base for the brightness.
        double val = (double)r + offset;
        
        // math: stretch the values around the center (128).
        val = (val - 128.0) * factor + 128.0;
        
        // Make sure the result is between 0 and 255.
        Uint8 f = clamp(val);
        
        // 6. Save the new pixel.
        // we set red, green, and blue to 'f' to make it grayscale.
        dst[i] = SDL_MapRGBA(res->format, f, f, f, a);
    }

    // 7. Unlock the images. 
    SDL_UnlockSurface(res);
    SDL_UnlockSurface(surface);
    
    return res;
}

SDL_Surface* apply_gamma(SDL_Surface *surface, double gamma) {
    // 1. Safety check.
    if (!surface) return NULL;

    // 2. Create a copy of the image.
    SDL_Surface *res = SDL_ConvertSurfaceFormat(surface,
                                                SDL_PIXELFORMAT_RGBA32, 0);
    if (!res) return NULL;

    // 3. Speed Optimization: 
    // Instead of doing complex math for every pixel (too slow),
    // we calculate the answer for every possible color value (0-255)
    // once and store it in a list called 'lut'.
    Uint8 lut[256];
    for (int i = 0; i < 256; i++) {
        double v = (double)i / 255.0;
        
        // The Gamma formula: result = value ^ gamma
        double corrected = pow(v, gamma) * 255.0;
        lut[i] = clamp(corrected);
    }

    SDL_LockSurface(surface);
    SDL_LockSurface(res);

    Uint32 *src = (Uint32*)surface->pixels;
    Uint32 *dst = (Uint32*)res->pixels;
    int len = surface->w * surface->h;

    // 4. Loop through every pixel.
    for (int i = 0; i < len; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(src[i], surface->format, &r, &g, &b, &a);
        
        // 5. Find the new value in our pre-calculated list.
        // We use the red value ('r') to look it up.
        Uint8 new_val = lut[r];
        
        // 6. Save the new pixel 
        dst[i] = SDL_MapRGBA(res->format, new_val, new_val, new_val, a);
    }

    SDL_UnlockSurface(res);
    SDL_UnlockSurface(surface);
    
    return res;
}
