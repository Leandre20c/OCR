#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <sys/stat.h>
#include "grid.h"
#include "image_utils.h"

#define OUT_SIZE 28

int main(int argc, char *argv[]) {
    if(argc < 2) {
        printf("Usage: %s image_path\n", argv[0]);
        return 1;
    }

    // Créer dossier dataset
    mkdir("dataset", 0755);

    if(SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("Erreur SDL_Init: %s\n", SDL_GetError());
        return 2;
    }
    if(!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        printf("Erreur IMG_Init: %s\n", IMG_GetError());
        SDL_Quit();
        return 3;
    }

    SDL_Surface *img = IMG_Load(argv[1]);
    if(!img) {
        printf("Impossible de charger l'image: %s\n", IMG_GetError());
        IMG_Quit();
        SDL_Quit();
        return 4;
    }

    printf("Image chargée: %dx%d\n", img->w, img->h);

    GridCoords coords;
    grid_get_default(&coords);

    int cell_w = grid_cell_width(&coords);
    int cell_h = grid_cell_height(&coords);

    printf("Grille: %dx%d\n", GRID_ROWS, GRID_COLS);
    printf("Cellule: %dx%d pixels\n", cell_w, cell_h);
    printf("Extraction...\n");

    for(int row = 0; row < GRID_ROWS; row++) {
        for(int col = 0; col < GRID_COLS; col++) {
            int x = coords.x_start + col * cell_w;
            int y = coords.y_start + row * cell_h;
            
            // ← Passe cell_w et cell_h maintenant
            crop_and_save_letter(img, x, y, cell_w, cell_h, OUT_SIZE, row, col);
        }
        printf("  Ligne %d/%d\n", row + 1, GRID_ROWS);
    }

    printf("✓ %d lettres extraites dans dataset/\n", GRID_ROWS * GRID_COLS);

    SDL_FreeSurface(img);
    IMG_Quit();
    SDL_Quit();
    return 0;
}

