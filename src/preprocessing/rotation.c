#include "preprocessing/rotation.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif


static double abs_double(double x) {
    return (x < 0.0) ? -x : x;
}

// Helper: Convert Degrees to Radians.
static double rad(double angle) {
    return angle * M_PI / 180.0;
}

/*
 * Helper: rot_get_val
 * Safely gets a pixel value.
 * Important: It checks if we are outside the image to avoid crashes.
 */
static Uint8 rot_get_val(SDL_Surface *s, int x, int y) {
    if (!s || x < 0 || x >= s->w || y < 0 || y >= s->h) return 0;
    
    Uint8 *p = (Uint8 *)s->pixels + y * s->pitch + x * s->format->BytesPerPixel;
    Uint32 pixel;
    
    // Read the pixel based on memory format.
    if (s->format->BytesPerPixel == 4) {
        pixel = *(Uint32*)p;
    } else if (s->format->BytesPerPixel == 3) {
        if (SDL_BYTEORDER == SDL_BIG_ENDIAN)
            pixel = p[0] << 16 | p[1] << 8 | p[2];
        else
            pixel = p[0] | p[1] << 8 | p[2] << 16;
    } else {
        pixel = *p;
    }

    Uint8 r, g, b, a;
    SDL_GetRGBA(pixel, s->format, &r, &g, &b, &a);
    return r; // Return red channel (grayscale).
}


SDL_Surface* rotate_surface(SDL_Surface *surface, double angle) {
    if (!surface) return NULL;

    // Optimization: If angle is very small, do nothing.
    if (abs_double(angle) < 0.1) {
        return SDL_ConvertSurface(surface, surface->format, 0);
    }

    // Pre-calculate math values.
    double r = rad(angle);
    double c = cos(r);
    double s = sin(r);

    int w = surface->w;
    int h = surface->h;

    // Calculate the new size of the image (it gets bigger when rotated).
    int nw = (int)(abs_double(w * c) + abs_double(h * s));
    int nh = (int)(abs_double(w * s) + abs_double(h * c));

    SDL_Surface *res = SDL_CreateRGBSurfaceWithFormat(0, nw, nh, 32,
                                                      SDL_PIXELFORMAT_RGBA32);
    if (!res) return NULL;

    // Fill the background with white.
    SDL_FillRect(res, NULL, SDL_MapRGBA(res->format, 255, 255, 255, 255));

    SDL_Surface *src = SDL_ConvertSurfaceFormat(surface,
                                                SDL_PIXELFORMAT_RGBA32, 0);
    if (!src) { SDL_FreeSurface(res); return NULL; }

    SDL_LockSurface(src);
    SDL_LockSurface(res);

    Uint32 *src_p = (Uint32*)src->pixels;
    Uint32 *dst_p = (Uint32*)res->pixels;
    
    // Center points of the images.
    int cx = w / 2; int cy = h / 2;
    int ncx = nw / 2; int ncy = nh / 2;

    // Loop through every pixel of the NEW image.
    for (int y = 0; y < nh; y++) {
        for (int x = 0; x < nw; x++) {
            
            // Math: Find which pixel from the OLD image goes here.
            int dx = x - ncx;
            int dy = y - ncy;
            int ox = (int)(dx * c + dy * s + cx);
            int oy = (int)(-dx * s + dy * c + cy);

            // If the old pixel is inside the image, copy it.
            if (ox >= 0 && ox < w && oy >= 0 && oy < h) {
                dst_p[y * nw + x] = src_p[oy * w + ox];
            }
        }
    }

    SDL_UnlockSurface(res);
    SDL_UnlockSurface(src);
    SDL_FreeSurface(src);
    return res;
}

/*
 * Helper: calculate_score
 * Checks if the text lines are horizontal.
 * How it works:
 * 1. It looks for edges.
 * 2. It counts how many edges are in each row.
 * 3. If the image is straight, some rows have MANY edges (text),
 * and some rows have ZERO edges (space between lines).
 * This creates a high score (variance).
 */
static double calculate_score(SDL_Surface *img) {
    if (!img) return 0.0;
    
    SDL_Surface *src = SDL_ConvertSurfaceFormat(img,
                                                SDL_PIXELFORMAT_RGBA32, 0);
    if (!src) return 0.0;
    
    int w = src->w;
    int h = src->h;
    long *proj = calloc(h, sizeof(long));
    if (!proj) { SDL_FreeSurface(src); return 0.0; }

    SDL_LockSurface(src);

    // Scan lines.
    for (int y = 1; y < h - 1; y++) {
        for (int x = 0; x < w; x++) {
            Uint8 top = rot_get_val(src, x, y - 1);
            Uint8 bot = rot_get_val(src, x, y + 1);
            
            // Check for horizontal edge (Vertical difference).
            if (abs(top - bot) > 50) {
                proj[y]++;
            }
        }
    }
    
    SDL_UnlockSurface(src);
    SDL_FreeSurface(src);

    // Calculate score (Sum of squares).
    double score = 0.0;
    for (int y = 0; y < h; y++) {
        score += (double)(proj[y] * proj[y]);
    }
    free(proj);
    return score;
}

double detect_rotation_angle(SDL_Surface *surface) {
    printf("Detecting skew...\n");
    double best_angle = 0.0;
    double max_score = -1.0;

    // 1. Coarse Search: Look roughly between -30 and 30 degrees.
    for (double a = -30.0; a <= 30.0; a += 5.0) {
        SDL_Surface *rot = rotate_surface(surface, a);
        double s = calculate_score(rot);
        SDL_FreeSurface(rot);
        if (s > max_score) { max_score = s; best_angle = a; }
    }
    
    // 2. Fine Search: Look closely around the best angle found.
    double coarse = best_angle;
    for (double a = coarse - 4.0; a <= coarse + 4.0; a += 1.0) {
        SDL_Surface *rot = rotate_surface(surface, a);
        double s = calculate_score(rot);
        SDL_FreeSurface(rot);
        if (s > max_score) { max_score = s; best_angle = a; }
    }

    printf("Angle: %.2f\n", best_angle);
    return best_angle;
}

SDL_Surface* auto_rotate_image(SDL_Surface *surface, double *angle_detected) {
    if (!surface) return NULL;
    double skew = detect_rotation_angle(surface);
    SDL_Surface *res = rotate_surface(surface, skew);
    if (angle_detected) *angle_detected = skew;
    
    // If rotation failed, return copy of original.
    return res ? res : SDL_ConvertSurface(surface, surface->format, 0);
}
