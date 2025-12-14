#include "segmentation/extractor.h"
#include "segmentation/grid.h"
#include "segmentation/list_solver.h" 
#include <SDL2/SDL_image.h>
#include <stdbool.h>
#include <math.h>

// --- CONFIG GRILLE ---
#define TARGET_SIZE 28
#define INK_THRESHOLD 210
#define GRID_MARGIN_RATIO 0.04f // Marge 4% 
#define GRID_OFFSET 1           // Offset 1px 
#define MIN_PIXEL_COUNT 5

// --- UTILS GRILLE ---
Uint8 get_gray(SDL_Surface *s, int x, int y) {
    if(x<0||x>=s->w||y<0||y>=s->h) return 255;
    Uint8 *p = (Uint8*)s->pixels + y*s->pitch + x*s->format->BytesPerPixel;
    Uint32 pix; if(s->format->BytesPerPixel==1) pix=*p; else if(s->format->BytesPerPixel==4) pix=*(Uint32*)p; else pix=p[0]|p[1]<<8|p[2]<<16;
    Uint8 r,g,b,a; SDL_GetRGBA(pix, s->format, &r,&g,&b,&a); return (r+g+b)/3;
}

SDL_Surface* create_surf(int w, int h) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_FillRect(s, NULL, SDL_MapRGBA(s->format, 255,255,255,255)); return s;
}

SDL_Surface* create_8bit() {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, TARGET_SIZE, TARGET_SIZE, 8, SDL_PIXELFORMAT_INDEX8);
    SDL_Color c[256]; for(int i=0;i<256;i++){c[i].r=c[i].g=c[i].b=i; c[i].a=255;}
    SDL_SetPaletteColors(s->format->palette, c, 0, 256); SDL_FillRect(s, NULL, 255); return s;
}

void auto_contrast(SDL_Surface *surf) {
    Uint8 min = 255, max = 0;
    for(int i=0; i<surf->w*surf->h; i++) {
        Uint32 *p = (Uint32*)surf->pixels + i; Uint8 r,g,b,a; SDL_GetRGBA(*p, surf->format, &r,&g,&b,&a);
        Uint8 val = (r+g+b)/3; if(val < min) min = val; if(val > max) max = val;
    }
    if(max - min < 20) return;
    for(int i=0; i<surf->w*surf->h; i++) {
        Uint32 *p = (Uint32*)surf->pixels + i; Uint8 r,g,b,a; SDL_GetRGBA(*p, surf->format, &r,&g,&b,&a);
        int val = ((r+g+b)/3 - min) * 255 / (max - min); if(val<0)val=0; if(val>255)val=255;
        *p = SDL_MapRGBA(surf->format, val, val, val, 255);
    }
}

void scale_save_grid(SDL_Surface *char_surf, const char *path) {
    if(!char_surf) { SDL_Surface *w = create_8bit(); SDL_SaveBMP(w, path); SDL_FreeSurface(w); return; }
    float ratio = (float)TARGET_SIZE * 0.70f; 
    float sw = ratio/char_surf->w; float sh = ratio/char_surf->h; float s = (sw<sh)?sw:sh;
    int fw = char_surf->w*s; int fh = char_surf->h*s; if(fw<1)fw=1; if(fh<1)fh=1;
    SDL_Surface *scaled = create_surf(TARGET_SIZE, TARGET_SIZE);
    SDL_Rect dst = {(TARGET_SIZE-fw)/2, (TARGET_SIZE-fh)/2, fw, fh};
    SDL_BlitScaled(char_surf, NULL, scaled, &dst);
    SDL_Surface *final = create_8bit();
    for(int i=0; i<28*28; i++) ((Uint8*)final->pixels)[i] = (get_gray(scaled, i%28, i/28)<180)?0:255;
    SDL_SaveBMP(final, path);
    SDL_FreeSurface(char_surf); SDL_FreeSurface(scaled); SDL_FreeSurface(final);
}

typedef struct { int id; int count; int min_x, min_y, max_x, max_y; float dist_center; } Blob;

SDL_Surface* get_centered_blob(SDL_Surface *src) {
    int w = src->w, h = src->h; int *lbl = calloc(w*h, sizeof(int));
    Blob best = {0}; best.dist_center = 99999.0f; int blob_id = 1; int *stk = malloc(w*h*2*sizeof(int)); 
    for(int y=0; y<h; y++) {
        for(int x=0; x<w; x++) {
            if(get_gray(src, x, y) < INK_THRESHOLD && lbl[y*w+x] == 0) {
                int sp = 0; stk[sp++] = x; stk[sp++] = y; lbl[y*w+x] = blob_id;
                Blob cur = {blob_id, 0, x, y, x, y, 0};
                while(sp > 0) {
                    int cy = stk[--sp]; int cx = stk[--sp]; cur.count++;
                    if(cx<cur.min_x) cur.min_x=cx; if(cx>cur.max_x) cur.max_x=cx;
                    if(cy<cur.min_y) cur.min_y=cy; if(cy>cur.max_y) cur.max_y=cy;
                    int dx[]={0,0,1,-1}, dy[]={1,-1,0,0};
                    for(int i=0; i<4; i++) {
                        int nx=cx+dx[i], ny=cy+dy[i];
                        if(nx>=0 && nx<w && ny>=0 && ny<h && lbl[ny*w+nx]==0 && get_gray(src, nx, ny)<INK_THRESHOLD) {
                            lbl[ny*w+nx] = blob_id; stk[sp++] = nx; stk[sp++] = ny;
                        }
                    }
                }
                bool touches_edge = (cur.min_x==0 || cur.min_y==0 || cur.max_x==w-1 || cur.max_y==h-1);
                if(cur.count > MIN_PIXEL_COUNT) {
                    if (!touches_edge || cur.count > (w*h)/4) {
                        float cx = (cur.min_x+cur.max_x)/2.0f; float cy = (cur.min_y+cur.max_y)/2.0f;
                        float d = sqrt(pow(cx-w/2, 2) + pow(cy-h/2, 2));
                        if (d < best.dist_center) best = cur;
                    }
                }
                blob_id++;
            }
        }
    }
    free(lbl); free(stk);
    if(best.count == 0) return NULL;
    int bw = best.max_x - best.min_x + 1; int bh = best.max_y - best.min_y + 1;
    SDL_Surface *out = create_surf(bw, bh);
    SDL_Rect r = {best.min_x, best.min_y, bw, bh};
    SDL_BlitSurface(src, &r, out, NULL);
    return out;
}

void process_grid(SDL_Surface *src, BBox box, const char *path) {
    int m = (int)(box.width * GRID_MARGIN_RATIO); if(m < 1) m = 1;
    int x = box.x + m + GRID_OFFSET; int y = box.y + m + GRID_OFFSET;
    int w = box.width - 2*m; int h = box.height - 2*m;
    if(w < 1) w=1; if(h < 1) h=1;
    SDL_Rect r = {x, y, w, h};
    SDL_Surface *cell = create_surf(w, h);
    SDL_BlitSurface(src, &r, cell, NULL);
    auto_contrast(cell); 
    SDL_Surface *blob = get_centered_blob(cell);
    SDL_FreeSurface(cell);
    scale_save_grid(blob, path);
}

// --- MAIN LOOP ---

ExtractionMetadata* extract_all_letters(const char *img_path, const char *out_dir, GridConfig *grid) {
    SDL_Surface *tmp = IMG_Load(img_path); if(!tmp) return NULL;
    SDL_Surface *src = SDL_ConvertSurfaceFormat(tmp, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(tmp);

    // Call solver list
    solve_word_list(src, grid->list_zone, out_dir);

    // grid traitment
    ExtractionMetadata *meta = malloc(sizeof(ExtractionMetadata));
    strncpy(meta->source_image, img_path, 255); meta->grid = *grid;
    meta->total_extracted = grid->rows * grid->cols;
    meta->letters = malloc(sizeof(LetterInfo) * meta->total_extracted);

    int cnt = 0; char path[512];
    for(int r=0; r<grid->rows; r++) {
        for(int c=0; c<grid->cols; c++) {
            BBox b = grid_get_cell_bbox(grid, r, c);
            LetterInfo *inf = &meta->letters[cnt];
            inf->row = r; inf->col = c; inf->source_bbox = b;
            grid_get_cell_label(r, c, inf->id);
            snprintf(inf->filename, 64, "letter_%s.bmp", inf->id);
            snprintf(path, 512, "%s/letters/%s", out_dir, inf->filename);
            process_grid(src, b, path);
            cnt++;
        }
    }
    SDL_FreeSurface(src);
    return meta;
}
void free_metadata(ExtractionMetadata *m) { if(m){ if(m->letters)free(m->letters); free(m); } }
void draw_rect_outline(SDL_Surface *s, BBox r, Uint32 c) { (void)s; (void)r; (void)c; }
void debug_draw_grid(const char *p, GridConfig *g) { (void)p; (void)g; }
