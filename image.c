#include "image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#pragma pack(push, 1)
typedef struct {
    uint16_t type;
    uint32_t size;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t offset;
} BMPHeader;

typedef struct {
    uint32_t size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bits;
    uint32_t compression;
    uint32_t imagesize;
    int32_t xresolution;
    int32_t yresolution;
    uint32_t ncolors;
    uint32_t importantcolors;
} BMPInfoHeader;
#pragma pack(pop)

Image* image_create(int width, int height) {
    Image *img = (Image*)malloc(sizeof(Image));
    img->width = width;
    img->height = height;
    img->data = (uint8_t*)calloc(width * height, 1);
    return img;
}

void image_free(Image *img) {
    if (img) {
        if (img->data) free(img->data);
        free(img);
    }
}

Image* image_load_bmp(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return NULL;

    BMPHeader header;
    BMPInfoHeader info;
    
    fread(&header, sizeof(BMPHeader), 1, f);
    fread(&info, sizeof(BMPInfoHeader), 1, f);
    
    if (header.type != 0x4D42) {
        fclose(f);
        return NULL;
    }
    
    int width = info.width;
    int height = abs(info.height);
    int bits = info.bits;
    int row_size = ((bits * width + 31) / 32) * 4;
    
    Image *img = image_create(width, height);
    fseek(f, header.offset, SEEK_SET);
    uint8_t *row_buffer = (uint8_t*)malloc(row_size);
    
    for (int y = height - 1; y >= 0; y--) {
        fread(row_buffer, 1, row_size, f);
        for (int x = 0; x < width; x++) {
            if (bits == 24) {
                uint8_t b = row_buffer[x * 3];
                uint8_t g = row_buffer[x * 3 + 1];
                uint8_t r = row_buffer[x * 3 + 2];
                img->data[y * width + x] = (r * 30 + g * 59 + b * 11) / 100;
            } else if (bits == 8) {
                img->data[y * width + x] = row_buffer[x];
            }
        }
    }
    
    free(row_buffer);
    fclose(f);
    return img;
}

Image* image_load_sdl(const char *filename) {
    SDL_Surface *surface = IMG_Load(filename);
    if (!surface) return NULL;
    
    SDL_Surface *rgb_surface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGB24, 0);
    SDL_FreeSurface(surface);
    if (!rgb_surface) return NULL;
    
    Image *img = image_create(rgb_surface->w, rgb_surface->h);
    SDL_LockSurface(rgb_surface);
    uint8_t *pixels = (uint8_t*)rgb_surface->pixels;
    
    for (int y = 0; y < rgb_surface->h; y++) {
        for (int x = 0; x < rgb_surface->w; x++) {
            int idx = y * rgb_surface->pitch + x * 3;
            uint8_t r = pixels[idx];
            uint8_t g = pixels[idx + 1];
            uint8_t b = pixels[idx + 2];
            img->data[y * img->width + x] = (r * 30 + g * 59 + b * 11) / 100;
        }
    }
    
    SDL_UnlockSurface(rgb_surface);
    SDL_FreeSurface(rgb_surface);
    return img;
}

void image_save_bmp(const char *filename, Image *img) {
    FILE *f = fopen(filename, "wb");
    if (!f) return;
    
    int row_size = ((img->width + 3) / 4) * 4;
    int image_size = row_size * img->height;
    
    BMPHeader header = {0x4D42, 54 + 1024 + image_size, 0, 0, 54 + 1024};
    BMPInfoHeader info = {40, img->width, img->height, 1, 8, 0, image_size, 0, 0, 256, 0};
    
    fwrite(&header, sizeof(BMPHeader), 1, f);
    fwrite(&info, sizeof(BMPInfoHeader), 1, f);
    
    for (int i = 0; i < 256; i++) {
        uint8_t color[4] = {i, i, i, 0};
        fwrite(color, 4, 1, f);
    }
    
    uint8_t padding[3] = {0, 0, 0};
    int pad = row_size - img->width;
    
    for (int y = img->height - 1; y >= 0; y--) {
        fwrite(&img->data[y * img->width], 1, img->width, f);
        if (pad > 0) fwrite(padding, 1, pad, f);
    }
    
    fclose(f);
}

void image_auto_threshold(Image *img) {
    int histogram[256] = {0};
    int total = img->width * img->height;
    
    for (int i = 0; i < total; i++) histogram[img->data[i]]++;
    
    int sum = 0;
    for (int i = 0; i < 256; i++) sum += i * histogram[i];
    
    int sumB = 0, wB = 0, wF = 0;
    double maxVar = 0;
    int threshold = 0;
    
    for (int t = 0; t < 256; t++) {
        wB += histogram[t];
        if (wB == 0) continue;
        wF = total - wB;
        if (wF == 0) break;
        
        sumB += t * histogram[t];
        double mB = (double)sumB / wB;
        double mF = (double)(sum - sumB) / wF;
        double varBetween = (double)wB * wF * (mB - mF) * (mB - mF);
        
        if (varBetween > maxVar) {
            maxVar = varBetween;
            threshold = t;
        }
    }
    
    for (int i = 0; i < total; i++) {
        img->data[i] = (img->data[i] < threshold) ? 0 : 255;
    }
}

Image* image_invert(Image *img) {
    Image *inv = image_create(img->width, img->height);
    for (int i = 0; i < img->width * img->height; i++) {
        inv->data[i] = 255 - img->data[i];
    }
    return inv;
}

Image* image_extract_region(Image *img, int x, int y, int w, int h) {
    Image *region = image_create(w, h);
    
    for (int ry = 0; ry < h; ry++) {
        for (int rx = 0; rx < w; rx++) {
            int src_x = x + rx;
            int src_y = y + ry;
            
            if (src_x >= 0 && src_x < img->width && src_y >= 0 && src_y < img->height) {
                region->data[ry * w + rx] = img->data[src_y * img->width + src_x];
            } else {
                region->data[ry * w + rx] = 255;
            }
        }
    }
    
    return region;
}

Image* image_normalize(Image *img, int target_size) {
    if (!img) return NULL;
    
    Image *normalized = image_create(target_size, target_size);
    memset(normalized->data, 255, target_size * target_size);
    
    float scale_x = (float)(target_size * 0.8) / img->width;
    float scale_y = (float)(target_size * 0.8) / img->height;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;
    
    int new_w = (int)(img->width * scale);
    int new_h = (int)(img->height * scale);
    int offset_x = (target_size - new_w) / 2;
    int offset_y = (target_size - new_h) / 2;
    
    for (int y = 0; y < new_h; y++) {
        for (int x = 0; x < new_w; x++) {
            int src_x = (int)(x / scale);
            int src_y = (int)(y / scale);
            
            if (src_x < img->width && src_y < img->height) {
                int dst_idx = (offset_y + y) * target_size + (offset_x + x);
                int src_idx = src_y * img->width + src_x;
                normalized->data[dst_idx] = img->data[src_idx];
            }
        }
    }
    
    return normalized;
}


