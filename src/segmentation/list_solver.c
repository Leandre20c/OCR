#include "segmentation/list_solver.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>

// --- CONFIG ---
#define TARGET_SZ 28 // Final output size
#define LIST_PAD 8 // Padding (whitespace) added around the extracted
#define FRAME_MARGIN 4 // Margin to ignore INSIDE
#define MIN_H 5 // Minimum height
#define MIN_W 2 // Minimum width

// --- HELPERS ---

static Uint8 get_gray(SDL_Surface *s, int x, int y) {
    if(x < 0 || x >= s->w || y < 0 || y >= s->h) return 255;
    Uint8 *p = (Uint8*)s->pixels + y * s->pitch + x * s->format->BytesPerPixel;
    Uint32 pix;
    if(s->format->BytesPerPixel == 1) pix = *p;
    else if(s->format->BytesPerPixel == 4) pix = *(Uint32*)p;
    else pix = p[0] | p[1] << 8 | p[2] << 16;
    Uint8 r, g, b, a;
    SDL_GetRGBA(pix, s->format, &r, &g, &b, &a);
    return (r + g + b) / 3;
}

static SDL_Surface* mk_surf(int w, int h) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_FillRect(s, NULL, SDL_MapRGBA(s->format, 255, 255, 255, 255));
    return s;
}

static SDL_Surface* mk_8bit() {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, TARGET_SZ, TARGET_SZ, 8, SDL_PIXELFORMAT_INDEX8);
    SDL_Color c[256];
    for(int i = 0; i < 256; i++) {
        c[i].r = c[i].g = c[i].b = i;
        c[i].a = 255;
    }
    SDL_SetPaletteColors(s->format->palette, c, 0, 256);
    SDL_FillRect(s, NULL, 255);
    return s;
}

static SDL_Surface* preprocess_clean(SDL_Surface *src) {
    SDL_Surface *out = mk_surf(src->w, src->h);
    long total = 0;
    for(int i=0; i<src->w*src->h; i++) total += get_gray(src, i%src->w, i/src->w);
    int avg = total / (src->w * src->h);
    
    // Seuil stable (Ne pas toucher)
    int threshold = (avg > 180) ? 140 : 110;

    SDL_LockSurface(src);
    SDL_LockSurface(out);
    for(int y = 0; y < src->h; y++) {
        for(int x = 0; x < src->w; x++) {
            Uint8 g = get_gray(src, x, y);
            Uint32 final_color;
            if (g > threshold) final_color = SDL_MapRGBA(out->format, 255, 255, 255, 255);
            else final_color = SDL_MapRGBA(out->format, 0, 0, 0, 255);
            * (Uint32 *)((Uint8 *)out->pixels + y * out->pitch + x * 4) = final_color;
        }
    }
    SDL_UnlockSurface(out);
    SDL_UnlockSurface(src);
    return out;
}

static void save_char_iso(SDL_Surface *src, const char *path) {
    if(!src || src->w == 0 || src->h == 0) return;

    float ratio = (float)src->h / (float)src->w;
    
    if (src->h < 10) return;
    if (src->h > 20 && src->w > 4 && ratio > 3.5f) return;
    if (ratio < 0.4f) return;

    int count = 0;
    for(int i = 0; i < src->w * src->h; i++) {
        if(get_gray(src, i % src->w, i / src->w) < 128) count++;
    }
    if(count < 5) return;

    float ratio_sz = (float)TARGET_SZ * 0.75f; 
    float sw = ratio_sz / src->w;
    float sh = ratio_sz / src->h;
    float s = (sw < sh) ? sw : sh;
    int fw = src->w * s;
    int fh = src->h * s;
    if(fw < 1) fw = 1; if(fh < 1) fh = 1;

    SDL_Surface *sc = mk_surf(TARGET_SZ, TARGET_SZ);
    SDL_Rect dst = {(TARGET_SZ - fw) / 2, (TARGET_SZ - fh) / 2, fw, fh};
    SDL_BlitScaled(src, NULL, sc, &dst);

    SDL_Surface *fin = mk_8bit();
    Uint8 *pixels = (Uint8*)fin->pixels;
    for(int i = 0; i < TARGET_SZ * TARGET_SZ; i++) {
        pixels[i] = (get_gray(sc, i % TARGET_SZ, i / TARGET_SZ) < 128) ? 0 : 255;
    }

    SDL_SaveBMP(fin, path);
    SDL_FreeSurface(sc);
    SDL_FreeSurface(fin);
}

void solve_word_list(SDL_Surface *full_img, BBox zone, const char *out_dir) {
    if(zone.width <= 0 || zone.height <= 0) return;

    int crop_x = zone.x + FRAME_MARGIN;
    int crop_y = zone.y + FRAME_MARGIN;
    int crop_w = zone.width - (2 * FRAME_MARGIN);
    int crop_h = zone.height - (2 * FRAME_MARGIN);

    if (crop_w <= 0 || crop_h <= 0) return;

    SDL_Surface *work_raw = mk_surf(crop_w + 2*LIST_PAD, crop_h + 2*LIST_PAD);
    SDL_Rect src_r = {crop_x, crop_y, crop_w, crop_h};
    SDL_Rect dst_r = {LIST_PAD, LIST_PAD, crop_w, crop_h};
    SDL_BlitSurface(full_img, &src_r, work_raw, &dst_r);

    SDL_Surface *work = preprocess_clean(work_raw);
    SDL_FreeSurface(work_raw);

    int w = work->w;
    int h = work->h;
    
    int *y_hist = calloc(h, sizeof(int));
    for(int y = 0; y < h; y++) {
        for(int x = 0; x < w; x++) { 
            if(get_gray(work, x, y) == 0) y_hist[y]++;
        }
    }

    int in_line = 0, start_y = 0, line_count = 0;
    char path[512];

    for(int y = 0; y < h; y++) {
        if(y_hist[y] > 0 && !in_line) {
            in_line = 1; start_y = y;
        }
        else if((y_hist[y] == 0 || y == h - 1) && in_line) {
            in_line = 0;
            int lh = y - start_y;
            if(lh < MIN_H) continue;

            int *x_hist = calloc(w, sizeof(int));
            for(int x = 0; x < w; x++) {
                for(int ly = start_y; ly < y; ly++) {
                    if(get_gray(work, x, ly) == 0) x_hist[x]++;
                }
            }

            int in_char = 0, s_x = 0, char_count = 0;
            int prev_pixels = 0;

            for(int x = 0; x < w; x++) {
                int current_width = (in_char) ? (x - s_x) : 0;
                int pixels_in_col = x_hist[x];
                
                int is_ink = (pixels_in_col > 0);

                
                if (current_width > 10) {
                    
                    // 1. Strict cut (if nothing, or barely nothing)
                    if (pixels_in_col <= 2) {
                        is_ink = 0; 
                    }
                    
                    // 2. Cut valley (Detect fall)
                    else if (prev_pixels > 5 && pixels_in_col < (prev_pixels * 0.6) && pixels_in_col <= 3) {
                        is_ink = 0;
                    }

                    // 3. Cut big block
                    else if (current_width > 18 && pixels_in_col < (lh * 0.6)) {
                        is_ink = 0;
                    }
                }

                if(is_ink && !in_char) {
                    in_char = 1; s_x = x;
                }
                else if((!is_ink || x == w - 1) && in_char) {
                    in_char = 0;
                    int cw = x - s_x;
                    
                    // Filter left noise M 
                    if(cw >= 3) {
                        SDL_Rect cr = {s_x, start_y, cw, lh};
                        
                        if (s_x < 2 || s_x + cw > w - 2) continue;

                        SDL_Surface *chr = mk_surf(cw, lh);
                        SDL_BlitSurface(work, &cr, chr, NULL);

                        snprintf(path, 512, "%s/letters/word_%d_%d.bmp", out_dir, line_count + 1, char_count + 1);
                        save_char_iso(chr, path);
                        
                        SDL_FreeSurface(chr);
                        char_count++;
                    }
                }
                prev_pixels = pixels_in_col;
            }
            free(x_hist);
            line_count++;
        }
    }
    free(y_hist);
    SDL_FreeSurface(work);
}


