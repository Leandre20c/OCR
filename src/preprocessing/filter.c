#include "preprocessing/filter.h"
#include <stdlib.h>
#include <math.h>

// helper functions

// we put the number back to positive if it is negative
static int abs_int(int x) { return (x < 0) ? -x : x; }

// useful function for the quick sort qsort
// it serves to compare two numbers to order them
static int compare_uint8(const void *a, const void *b) {
    return (*(Uint8*)a - *(Uint8*)b);
}

// this function gets the gray pixel value at coordinates x and y
// it manages the different image formats to avoid errors
static Uint8 get_p(SDL_Surface *s, int x, int y) {
    // if we are outside the image we return 0
    if (x < 0 || x >= s->w || y < 0 || y >= s->h) return 0;
    int bpp = s->format->BytesPerPixel;
    Uint8 *p = (Uint8 *)s->pixels + y * s->pitch + x * bpp;
    Uint32 pixel;

    // we read the pixel value depending on how it is stored in memory
    if (bpp == 4) pixel = *(Uint32*)p;
    else if (bpp == 3) {
        if (SDL_BYTEORDER == SDL_BIG_ENDIAN)
            pixel = p[0] << 16 | p[1] << 8 | p[2];
        else
            pixel = p[0] | p[1] << 8 | p[2] << 16;
    } else pixel = *p;

    Uint8 r, g, b, a;
    SDL_GetRGBA(pixel, s->format, &r, &g, &b, &a);
    return r; // we return just the red because in gray everything is the same
}

// here we change the pixel color at position x and y to gray
static void set_p(SDL_Surface *s, int x, int y, Uint8 val) {
    if (x < 0 || x >= s->w || y < 0 || y >= s->h) return;
    int bpp = s->format->BytesPerPixel;
    Uint8 *p = (Uint8 *)s->pixels + y * s->pitch + x * bpp;
    *(Uint32*)p = SDL_MapRGBA(s->format, val, val, val, 255);
}

// filtering functions

// this function tries to guess if the image has a lot of noise or not
// it looks at color differences between neighbors
double detect_noise_level(SDL_Surface *src) {
    if (!src) return 0.0;
    SDL_LockSurface(src);
    long total_diff = 0;
    int count = 0;
    int w = src->w;
    int h = src->h;
    
    // we go through the image but skipping one pixel every two to go faster
    for (int y = 1; y < h - 1; y += 2) {
        for (int x = 1; x < w - 1; x += 2) {
            Uint8 center = get_p(src, x, y);
            // if the pixel is too black it is surely text so we ignore
            if (center < 50) continue; 

            // we calculate the difference with neighbors left right up down
            int d = abs_int(center - get_p(src, x-1, y)) +
                    abs_int(center - get_p(src, x+1, y)) +
                    abs_int(center - get_p(src, x, y-1)) +
                    abs_int(center - get_p(src, x, y+1));

            total_diff += d;
            count++;
        }
    }
    SDL_UnlockSurface(src);
    if (count == 0) return 0.0;
    return (double)total_diff / (count * 4.0);
}

// it is the main filter that allows removing shadows
// instead of a global limit we look at the local average around the pixel
SDL_Surface* apply_adaptive_threshold(SDL_Surface *src, int windowSize, 
                                      int constantC) {
    if (!src) return NULL;
    // we make a temp copy to read original values
    SDL_Surface *temp = SDL_ConvertSurfaceFormat(src, 
                                                 SDL_PIXELFORMAT_RGBA32, 0);
    // and an empty surface to write the clean result
    SDL_Surface *dest = SDL_CreateRGBSurfaceWithFormat(0, temp->w, temp->h, 
                                            32, SDL_PIXELFORMAT_RGBA32);
    
    if (!temp || !dest) return NULL;

    SDL_LockSurface(temp);
    SDL_LockSurface(dest);
    
    int w = temp->w;
    int h = temp->h;
    int halfWin = windowSize / 2;

    // we go through every pixel of the image
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            long sum = 0;
            int count = 0;

            // here we calculate the average of the zone around the pixel
            for (int wy = y - halfWin; wy <= y + halfWin; wy++) {
                for (int wx = x - halfWin; wx <= x + halfWin; wx++) {
                     if (wx >= 0 && wx < w && wy >= 0 && wy < h) {
                        sum += get_p(temp, wx, wy);
                        count++;
                     }
                }
            }
            
            Uint8 localMean = (count > 0) ? (sum / count) : 0;
            Uint8 pixelVal = get_p(temp, x, y);

            // if the pixel is darker than local average minus the constant
            // then it is black otherwise it is white
            if (pixelVal < (localMean - constantC)) {
                set_p(dest, x, y, 0); 
            } else {
                set_p(dest, x, y, 255);
            }
        }
    }
    SDL_UnlockSurface(dest);
    SDL_UnlockSurface(temp);
    SDL_FreeSurface(temp);
    return dest;
}

// median filter to remove small parasite dots
// it is important to pass it after the adaptive threshold
SDL_Surface* smart_remove_noise(SDL_Surface *src) {
    if (!src) return NULL;
    // convert format for easier handling
    SDL_Surface *temp = SDL_ConvertSurfaceFormat(src, 
                                                 SDL_PIXELFORMAT_RGBA32, 0);
    // create destination surface
    SDL_Surface *dest = SDL_CreateRGBSurfaceWithFormat(0, temp->w, temp->h, 
                                            32, SDL_PIXELFORMAT_RGBA32);
    
    SDL_LockSurface(temp);
    SDL_LockSurface(dest);
    int w = temp->w;
    int h = temp->h;
    Uint8 window[9];

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            // on the edges we cannot filter so we just copy the pixel
            if (x == 0 || y == 0 || x == w - 1 || y == h - 1) {
                set_p(dest, x, y, get_p(temp, x, y));
                continue;
            }
            // we get the 9 neighbors around the pixel
            int k = 0;
            for (int j = -1; j <= 1; j++)
                for (int i = -1; i <= 1; i++)
                    window[k++] = get_p(temp, x + i, y + j);
            
            // we sort the list of neighbors from smallest to largest
            // and we take the middle one to replace the current pixel
            // that allows eliminating extreme values so the noise
            qsort(window, 9, sizeof(Uint8), compare_uint8);
            set_p(dest, x, y, window[4]);
        }
    }
    SDL_UnlockSurface(dest);
    SDL_UnlockSurface(temp);
    SDL_FreeSurface(temp);
    return dest;
}
