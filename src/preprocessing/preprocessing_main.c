#include <stdio.h>
#include <stdlib.h>
#include <err.h>
#include "preprocessing/pipeline.h"
#include "preprocessing/loader.h"
#include "preprocessing/grayscale.h"
#include "preprocessing/rotation.h"
#include "preprocessing/grilledetect.h"
#include "preprocessing/filter.h"
#include "preprocessing/contrast.h"

// This function writes the position of the boxes in a text file
void save_coordinates(const char *filename, Rectangle grid, Rectangle word_list) {
    FILE *f = fopen(filename, "w");
    if (f == NULL) errx(EXIT_FAILURE, "Error: cannot create %s", filename);

    fprintf(f, "# Grid and Word List Coordinates\n");

    if (grid.found) {
        fprintf(f, "GRID\n%d %d\n%d %d\n%d %d\n%d %d\n\n",
                grid.x, grid.y, grid.x + grid.width, grid.y,
                grid.x + grid.width, grid.y + grid.height, grid.x, grid.y + grid.height);
    } else {
        fprintf(f, "GRID\nNOT_FOUND\n\n");
    }

    if (word_list.found) {
        fprintf(f, "WORD_LIST\n%d %d\n%d %d\n%d %d\n%d %d\n\n",
                word_list.x, word_list.y, word_list.x + word_list.width, word_list.y,
                word_list.x + word_list.width, word_list.y + word_list.height,
                word_list.x, word_list.y + word_list.height);
    } else {
        fprintf(f, "WORD_LIST\nNOT_FOUND\n\n");
    }
    fclose(f);
}

// Helper to draw a thick colored line around the detected area
void draw_rectangle(SDL_Surface *surface, Rectangle rect, Uint8 r, Uint8 g, Uint8 b) {
    if (!surface) return;
    Uint32 color = SDL_MapRGB(surface->format, r, g, b);
    int thickness = 4;
    SDL_Rect top = {rect.x, rect.y, rect.width, thickness};
    SDL_FillRect(surface, &top, color);
    SDL_Rect bottom = {rect.x, rect.y + rect.height - thickness, rect.width, thickness};
    SDL_FillRect(surface, &bottom, color);
    SDL_Rect left = {rect.x, rect.y, thickness, rect.height};
    SDL_FillRect(surface, &left, color);
    SDL_Rect right = {rect.x + rect.width - thickness, rect.y, thickness, rect.height};
    SDL_FillRect(surface, &right, color);
}

// Takes the image and paints the result boxes on top of it
SDL_Surface* redraw_detections(SDL_Surface *base, Rectangle grid, Rectangle word_list) {
    SDL_Surface *result = SDL_ConvertSurface(base, base->format, 0);
    if (!result) errx(EXIT_FAILURE, "Error creating surface copy");
    if (grid.found) draw_rectangle(result, grid, 255, 20, 147); 
    if (word_list.found) draw_rectangle(result, word_list, 138, 43, 226);
    return result;
}

int run_preprocessing(const char* input_path, const char* output_image_path, const char* output_coords_path) {
    printf("--- Running Preprocessing on %s ---\n", input_path);

    SDL_Surface *original = load_image(input_path);
    if (!original) {
        warnx("Load image failed for: %s", input_path);
        return 1;
    }

    SDL_Surface *grayscale = convert_to_grayscale(original);
    SDL_FreeSurface(original);
    if (!grayscale) {
        warnx("Grayscale conversion failed.");
        return 1;
    }

    double noise = detect_noise_level(grayscale);
    printf(" > Detected Noise Level: %.2f\n", noise);

    SDL_Surface *processed = NULL;
    if (noise < 7.0) {
        printf(" > Noisy Image. Applying Deep Clean.\n");
        SDL_Surface *temp = apply_adaptive_threshold(grayscale, 21, 15);
        if (!temp) {
            warnx("Adaptive threshold failed.");
            SDL_FreeSurface(grayscale);
            return 1;
        }
        processed = smart_remove_noise(temp);
        SDL_FreeSurface(temp);
    } else {
        printf(" > Clean Image. Applying Gamma.\n");
        processed = apply_gamma(grayscale, 1.5);
    }

    if (!processed) {
        warnx("Filtering failed.");
        SDL_FreeSurface(grayscale);
        return 1;
    }
    SDL_FreeSurface(grayscale);

    double skew = 0.0;
    SDL_Surface *rotated_image = auto_rotate_image(processed, &skew);
    SDL_FreeSurface(processed);
    if (!rotated_image) {
        warnx("Auto-rotation failed.");
        return 1;
    }

    printf(" > Detecting grid and word list...\n");
    Rectangle grid = detect_grid(rotated_image);
    Rectangle word_list = detect_word_list(rotated_image, grid);

    SDL_Surface* display_image = redraw_detections(rotated_image, grid, word_list);

    printf(" > Saving results...\n");
    save_image(output_image_path, display_image);
    save_coordinates(output_coords_path, grid, word_list);

    SDL_FreeSurface(rotated_image);
    SDL_FreeSurface(display_image);

    printf("--- Preprocessing OK ---\n");
    return 0;
}