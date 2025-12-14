#include "preprocessing/grayscale.h"
#include <stdio.h>
#include <stdlib.h>
#include <err.h>

//convert in grayscale
SDL_Surface* convert_to_grayscale(SDL_Surface *surface) {
    if (surface == NULL) {
        errx(EXIT_FAILURE, "Surface NULL in convert_to_grayscale");
        return NULL;
    }

    // Create new surface 32 bits RGBA
    SDL_Surface *grayscale = SDL_CreateRGBSurface(
        0, //no flag
        surface->w,
        surface->h,
        32, //depth color 32 bit/pixel 
        0xFF000000, //red 
        0x00FF0000, //green
        0x0000FF00, //blue
        0x000000FF  //alpha (transparency)
    );

    if (grayscale == NULL) {
        errx(EXIT_FAILURE, "Error creation surface grayscale");
        return NULL;
    }

    // Convert source surface format
    SDL_Surface *converted = SDL_ConvertSurfaceFormat(surface, 
            SDL_PIXELFORMAT_RGBA32, 0);
    if (converted == NULL) {
        errx(EXIT_FAILURE, "Error conversion format");
        SDL_FreeSurface(grayscale);
        return NULL;
    }

    SDL_LockSurface(converted); // memory lock
    SDL_LockSurface(grayscale);

    Uint32 *src_pixels = (Uint32*)converted->pixels;
    Uint32 *dst_pixels = (Uint32*)grayscale->pixels;

    // scan every pixel
    for (int y = 0; y < surface->h; y++) {
        for (int x = 0; x < surface->w; x++) {
            int index = y * surface->w + x;
            Uint32 pixel = src_pixels[index];

            // Extract RGB components
            Uint8 r, g, b, a;
            SDL_GetRGBA(pixel, converted->format, &r, &g, &b, &a);

            // gray conversion formula
            // using human perception of brightness
            // Green : The eye is MOST sensitive to this color (58.7%)
            // RED : Average sensitivity (29.9%)
            // BLUE : The eye is LEAST sensitive to this color (11.4%)
            Uint8 gray = (Uint8)(0.299 * r + 0.587 * g + 0.114 * b);

            // Create the new pixel
            dst_pixels[index] = SDL_MapRGBA(grayscale->format, gray, gray, 
                    gray, a);
        }
    }

    //unlock memory and free
    SDL_UnlockSurface(grayscale);
    SDL_UnlockSurface(converted);
    SDL_FreeSurface(converted);

    return grayscale;
}

// Convert in black and white with threshold
SDL_Surface* convert_to_bw(SDL_Surface *grayscale, Uint8 threshold) {
    if (grayscale == NULL) {
        errx(EXIT_FAILURE, "Surface NULL in convert_to_bw");
        return NULL;
    }

    //same as in convert_to_grayscale
    SDL_Surface *bw = SDL_CreateRGBSurface(
        0,
        grayscale->w,
        grayscale->h,
        32,
        0xFF000000,
        0x00FF0000,
        0x0000FF00,
        0x000000FF
    );

    if (bw == NULL) {
        errx(EXIT_FAILURE, "Error creation surface N&B");
        return NULL;
    }

    //convert source surface
    SDL_Surface *converted = SDL_ConvertSurfaceFormat(grayscale, 
            SDL_PIXELFORMAT_RGBA32, 0);
    if (converted == NULL) {
        errx(EXIT_FAILURE, "Error conversion format");
        SDL_FreeSurface(bw);
        return NULL;
    }

    SDL_LockSurface(converted);
    SDL_LockSurface(bw);

    Uint32 *src_pixels = (Uint32*)converted->pixels;
    Uint32 *dst_pixels = (Uint32*)bw->pixels;

    for (int y = 0; y < grayscale->h; y++) {
        for (int x = 0; x < grayscale->w; x++) {
            int index = y * grayscale->w + x;
            Uint32 pixel = src_pixels[index];

            Uint8 r, g, b, a;
            SDL_GetRGBA(pixel, converted->format, &r, &g, &b, &a);

            // threshold : if pixel > thresh → white (255), else → black (0)
            Uint8 value = (r > threshold) ? 255 : 0;

            dst_pixels[index] = SDL_MapRGBA(bw->format, value, value, value,
                    a);
        }
    }

    SDL_UnlockSurface(bw);
    SDL_UnlockSurface(converted);
    SDL_FreeSurface(converted);

    return bw;
}


//calculate the optimal threshold using Otsu's method
//The Otsu method automatically calculates an optimal threshold for binarizing
//an image by separating the background and the object.
//It analyzes the grayscale histogram and tests all possible thresholds.
//For each threshold, it divides the pixels into two classes: 
//those below (background) and those above (object), then calculates
//the intra-class variance (dispersion within each group) and the 
//inter-class variance (separation between groups).
//The optimal threshold is the one that minimizes intra-class variance or, 
//equivalently, maximizes inter-class variance, ensuring the clearest 
//possible separation between the two regions of the image.
Uint8 calculate_otsu_threshold(SDL_Surface *grayscale) {
    if (grayscale == NULL) {
        errx(EXIT_FAILURE, "Surface NULL in calculate_otsu_threshold");
        return 128; // default value
    }

    // Calculate the histogram
    int histogram[256] = {0};
    int total_pixels = grayscale->w * grayscale->h;

    SDL_Surface *converted = SDL_ConvertSurfaceFormat(grayscale,
            SDL_PIXELFORMAT_RGBA32, 0);
    if (converted == NULL) {
        errx(EXIT_FAILURE, "Error conversion format");
        return 128;
    }

    SDL_LockSurface(converted);
    Uint32 *pixels = (Uint32*)converted->pixels;

    for (int i = 0; i < total_pixels; i++) {
        Uint8 r, g, b, a;
        SDL_GetRGBA(pixels[i], converted->format, &r, &g, &b, &a);
        histogram[r]++; // using red only because the image is in grayscale
    }

    SDL_UnlockSurface(converted);
    SDL_FreeSurface(converted);

    // Otsu's method
    double sum = 0;
    //Goes through every possible shade of gray
    for (int i = 0; i < 256; i++) {
        sum += i * histogram[i]; //Add (intensity * frequency)
    }

    double sumB = 0;
    int wB = 0; //background 
    int wF = 0; //foreground
    double varMax = 0; //Best inter-class variance found
    Uint8 threshold = 0;

    // Tests all possible thresholds from 0 to 255
    for (int t = 0; t < 256; t++) {
        wB += histogram[t]; // Adds the pixels of level t to the background
                            // class
        if (wB == 0) continue;

        wF = total_pixels - wB; // Remaining pixels = foreground class
        if (wF == 0) break;

        sumB += (double)(t * histogram[t]);  // Adds intensity * frequency 
                                             // to the background total
        // Average intensities
        double mB = sumB / wB; 
        double mF = (sum - sumB) / wF;

        // Inter-class variance:
        // wB * wF * (mB - mF)²
        double varBetween = (double)wB * (double)wF * (mB - mF) * (mB - mF);

        // If the separation is better than the previous one
        if (varBetween > varMax) {
            varMax = varBetween; // We update the best variance
            threshold = (Uint8)t;
        }
    }

    return threshold;
}
