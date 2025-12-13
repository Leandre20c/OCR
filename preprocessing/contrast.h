#ifndef CONTRAST_H
#define CONTRAST_H

#include <SDL2/SDL.h>

/*
 * Function: adjust_contrast
 * Changes the contrast of an image.
 * It uses a linear formula. It multiplies the color by 'factor'
 * and adds 'offset' to it.
 * surface: The image to change.
 * factor:  The multiplier for the contrast.
 * offset:  The value added to the color.
 * returns: A new image with the contrast changed.
 */
SDL_Surface* adjust_contrast(SDL_Surface *surface, double factor, int offset);

/*
 * Function: apply_gamma
 * Changes the brightness of an image using "Gamma Correction".
 * How it works:
 * - Gamma < 1.0: The image becomes brighter.
 * - Gamma > 1.0: The image becomes darker. This is helpful to see
 * faint text clearly.
 * Tip: For faint grids, use a gamma between 2.0 and 3.0.
 * surface: The image to change.
 * gamma:   The value for the correction.
 * returns: A new image with the gamma applied.
 */
SDL_Surface* apply_gamma(SDL_Surface *surface, double gamma);

#endif
