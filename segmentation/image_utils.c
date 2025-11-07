#include "image_utils.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>

void crop_and_save_letter(SDL_Surface *src, int x, int y, int cell_w, int cell_h, 
                          int out_size, int row, int col) {
    // 1. Extraire la cellule complète (taille réelle)
    SDL_Rect src_rect = {x, y, cell_w, cell_h};
    
    SDL_Surface *cell = SDL_CreateRGBSurface(0, cell_w, cell_h, 32,
                                              0x00FF0000, 0x0000FF00, 
                                              0x000000FF, 0xFF000000);
    
    SDL_BlitSurface(src, &src_rect, cell, NULL);
    
    // 2. Créer surface de sortie 28×28
    SDL_Surface *letter = SDL_CreateRGBSurface(0, out_size, out_size, 32,
                                                0x00FF0000, 0x0000FF00,
                                                0x000000FF, 0xFF000000);
    
    // 3. Remplir en blanc
    SDL_FillRect(letter, NULL, SDL_MapRGB(letter->format, 255, 255, 255));
    
    // 4. Calculer échelle (garder ratio + marge)
    float scale = (out_size * 0.8f) / ((cell_w > cell_h) ? cell_w : cell_h);
    int new_w = (int)(cell_w * scale);
    int new_h = (int)(cell_h * scale);
    
    // 5. Redimensionner la cellule
    SDL_Surface *resized = SDL_CreateRGBSurface(0, new_w, new_h, 32,
                                                 0x00FF0000, 0x0000FF00,
                                                 0x000000FF, 0xFF000000);
    
    SDL_Rect dst_rect = {0, 0, new_w, new_h};
    SDL_BlitScaled(cell, NULL, resized, &dst_rect);
    
    // 6. Centrer dans la surface 28×28
    int offset_x = (out_size - new_w) / 2;
    int offset_y = (out_size - new_h) / 2;
    
    SDL_Rect final_rect = {offset_x, offset_y, new_w, new_h};
    SDL_BlitSurface(resized, NULL, letter, &final_rect);
    
    // 7. Convertir en 8-bit grayscale pour BMP plus petit
    SDL_Surface *grayscale = SDL_CreateRGBSurface(0, out_size, out_size, 8, 0, 0, 0, 0);
    
    // Créer palette de gris
    SDL_Color palette[256];
    for (int i = 0; i < 256; i++) {
        palette[i].r = palette[i].g = palette[i].b = i;
    }
    SDL_SetPaletteColors(grayscale->format->palette, palette, 0, 256);
    
    // Convertir pixels en niveaux de gris
    SDL_LockSurface(letter);
    SDL_LockSurface(grayscale);
    
    for (int py = 0; py < out_size; py++) {
        for (int px = 0; px < out_size; px++) {
            Uint32 pixel = ((Uint32*)letter->pixels)[py * letter->w + px];
            Uint8 r, g, b;
            SDL_GetRGB(pixel, letter->format, &r, &g, &b);
            
            // Conversion en niveaux de gris
            Uint8 gray = (r * 30 + g * 59 + b * 11) / 100;
            ((Uint8*)grayscale->pixels)[py * grayscale->w + px] = gray;
        }
    }
    
    SDL_UnlockSurface(grayscale);
    SDL_UnlockSurface(letter);
    
    // 8. Sauvegarder en BMP avec nom ligne-colonne
    char filename[64];
    
    // Convertir row → lettre (A-Z)
    char row_letter;
    if (row < 26) {
        row_letter = 'A' + row;
    } else {
        row_letter = 'Z';
    }
    
    // Format: letter_A1.bmp
    snprintf(filename, sizeof(filename), "dataset/letter_%c%d.bmp", 
             row_letter, col + 1);
    
    SDL_SaveBMP(grayscale, filename);
    
    SDL_FreeSurface(grayscale);
    SDL_FreeSurface(resized);
    SDL_FreeSurface(cell);
    SDL_FreeSurface(letter);
}




