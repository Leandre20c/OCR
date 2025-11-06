#ifndef IMAGE_H
#define IMAGE_H

#include <stdint.h>

typedef struct {
    uint8_t *data;
    int width;
    int height;
} Image;

Image* image_create(int width, int height);
Image* image_load_bmp(const char *filename);
Image* image_load_sdl(const char *filename);
void image_save_bmp(const char *filename, Image *img);
void image_free(Image *img);
void image_auto_threshold(Image *img);
Image* image_invert(Image *img);
Image* image_extract_region(Image *img, int x, int y, int w, int h);
Image* image_normalize(Image *img, int target_size);

#endif


