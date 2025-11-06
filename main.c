#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "image.h"
#include "segmentation.h"

int main(int argc, char *argv[]) {
    const char *coords_file = "coordinates.txt";
    const char *image_file = "output_detected.png";
    const char *output_dir = "dataset";
    
    if (argc >= 2) coords_file = argv[1];
    if (argc >= 3) image_file = argv[2];
    if (argc >= 4) output_dir = argv[3];
    
    printf("=== P2: IMAGE SEGMENTATION ===\n");
    printf("Coordinates: %s\n", coords_file);
    printf("Image:       %s\n", image_file);
    printf("Output:      %s/\n\n", output_dir);
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL init failed: %s\n", SDL_GetError());
        return 1;
    }
    
    if (!(IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) & (IMG_INIT_PNG | IMG_INIT_JPG))) {
        printf("SDL_image init failed: %s\n", IMG_GetError());
        SDL_Quit();
        return 1;
    }
    
    char cmd[512];
    sprintf(cmd, "mkdir -p %s", output_dir);
    system(cmd);
    
    printf("[1/6] Loading P1 coordinates...\n");
    P1Coordinates *coords = load_coordinates(coords_file);
    if (!coords) {
        printf("\nERROR: Cannot parse coordinates file!\n");
        IMG_Quit();
        SDL_Quit();
        return 1;
    }
    
    printf("\n[2/6] Loading image...\n");
    Image *img = NULL;
    
    if (strstr(image_file, ".bmp")) {
        img = image_load_bmp(image_file);
    } else {
        img = image_load_sdl(image_file);
    }
    
    if (!img) {
        printf("ERROR: Cannot load image\n");
        free(coords);
        IMG_Quit();
        SDL_Quit();
        return 1;
    }
    
    printf("      Loaded: %dx%d pixels\n", img->width, img->height);
    
    printf("\n[3/6] Binarizing (Otsu)...\n");
    image_auto_threshold(img);
    Image *inverted = image_invert(img);
    
    printf("\n[4/6] Processing grid region...\n");
    printf("      Extracting region: (%d,%d) %dx%d\n",
           coords->grid_x, coords->grid_y, coords->grid_w, coords->grid_h);
    
    Image *grid_region = image_extract_region(inverted, 
        coords->grid_x, coords->grid_y, coords->grid_w, coords->grid_h);
    
    GridLines *lines = detect_grid_lines(grid_region);
    
    if (lines->h_count < 2 || lines->v_count < 2) {
        printf("WARNING: Grid detection failed!\n");
    }
    
    extract_and_save_grid_cells(grid_region, lines, output_dir);
    
    printf("\n[5/6] Processing word list region...\n");
    
    if (coords->list_w > 0 && coords->list_h > 0) {
        printf("      Extracting region: (%d,%d) %dx%d\n",
               coords->list_x, coords->list_y, coords->list_w, coords->list_h);
        
        Image *list_region = image_extract_region(inverted,
            coords->list_x, coords->list_y, coords->list_w, coords->list_h);
        
        printf("\n[6/6] Detecting letters...\n");
        Components *comp = find_connected_components(list_region);
        printf("      Found %d components\n", comp->count);
        
        extract_and_save_letters(list_region, comp, output_dir);
        
        image_free(list_region);
        free_components(comp);
    } else {
        printf("      No word list region defined\n");
    }
    
    image_free(img);
    image_free(inverted);
    image_free(grid_region);
    free_grid_lines(lines);
    free(coords);
    
    IMG_Quit();
    SDL_Quit();
    
    printf("\n=== SEGMENTATION COMPLETE ===\n");
    printf("✓ Output: %s/letter_grid_*.bmp\n", output_dir);
    printf("✓ Output: %s/letter_list_*.bmp\n", output_dir);
    printf("\n🎯 Ready for P3 neural network training!\n");
    
    return 0;
}
