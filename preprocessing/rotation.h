#ifndef ROTATION_H
#define ROTATION_H

#include <SDL2/SDL.h>

/*
 * Function: rotate_surface
 * Rotates an image by a specific angle.
 * surface: The image to rotate.
 * angle: The angle in degrees.
 * returns: A new image that is rotated.
 * The new image will be larger to fit the corners.
 */
SDL_Surface* rotate_surface(SDL_Surface *surface, double angle);

/*
 * Function: auto_rotate_image
 * Automatically straightens the text in the image.
 * It tries many angles to find the one where the text lines
 * look perfectly horizontal.
 * surface: The image to fix.
 * angle_detected: We write the found angle here.
 * returns: A new, straightened image.
 */
SDL_Surface* auto_rotate_image(SDL_Surface *surface, double *angle_detected);

#endif
