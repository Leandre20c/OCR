#include <stdio.h>
#include <stdlib.h>
#include <err.h>
#include "ui.h"
#include "loader.h"
#include "grayscale.h"
#include "rotation.h"
#include "grilledetect.h"

#define WINDOW_WIDTH 1200
#define WINDOW_HEIGHT 900

/* Save coordinates to file */
void save_coordinates(const char *filename, Rectangle grid, 
        Rectangle word_list) {
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        errx(EXIT_FAILURE, "Error: cannot create %s", filename);
    }

    fprintf(f, "# Grid and Word List Coordinates\n");

    if (grid.found) {
        fprintf(f, "GRID\n");
        fprintf(f, "%d %d\n", grid.x, grid.y);
        fprintf(f, "%d %d\n", grid.x + grid.width, grid.y);
        fprintf(f, "%d %d\n", grid.x + grid.width, grid.y + grid.height);
        fprintf(f, "%d %d\n", grid.x, grid.y + grid.height);
        fprintf(f, "\n");
    } else {
        fprintf(f, "GRID\nNOT_FOUND\n\n");
    }

    if (word_list.found) {
        fprintf(f, "WORD_LIST\n");
        fprintf(f, "%d %d\n", word_list.x, word_list.y);
        fprintf(f, "%d %d\n", word_list.x + word_list.width, word_list.y);
        fprintf(f, "%d %d\n", word_list.x + word_list.width, 
                word_list.y + word_list.height);
        fprintf(f, "%d %d\n", word_list.x, 
                word_list.y + word_list.height);
        fprintf(f, "\n");
    } else {
        fprintf(f, "WORD_LIST\nNOT_FOUND\n\n");
    }

    fclose(f);
}

/* Redraw detection rectangles */
SDL_Surface* redraw_detections(SDL_Surface *base, 
        Rectangle grid, Rectangle word_list) {
    SDL_Surface *result = SDL_ConvertSurface(base, base->format, 0);
    if (result == NULL) {
        errx(EXIT_FAILURE, "Error creating surface copy");
    }
    
    if (grid.found) {
        draw_rectangle(result, grid, 255, 105, 180);
    }
    
    if (word_list.found) {
        draw_rectangle(result, word_list, 138, 43, 226);
    }
    
    return result;
}

int main(int argc, char *argv[]) {
    
    if (argc != 2) {
        errx(EXIT_FAILURE, "Usage: %s <image_path>", argv[0]);
    }
    

      /* --- USER INSTRUCTIONS --- */
    printf("\n=== IMAGE GRID DETECTION TOOL ===\n\n");
    printf("Controls:\n");
    printf("  →  \t: Rotate +5 degrees\n");
    printf("  ←  \t: Rotate -5 degrees\n");
    printf("  ↑  \t: Rotate +1 degree (fine adjustment)\n");
    printf("  ↓  \t: Rotate -1 degree (fine adjustment)\n");
    printf("  R  \t: Reset rotation to 0°\n");
    printf("  ENTER \t: Validate rotation and detect regions\n");
    printf("  CTRL+S \t: Save detected image and coordinates\n");
    printf("  Q or ESC \t: Quit the program\n\n");
    printf("Workflow:\n");
    printf("  1. Adjust rotation using arrows.\n");
    printf("  2. Press ENTER to detect grid and word list.\n");
    printf("  3. If correct, press CTRL+S to save results.\n");
    printf("  4. Press Q to quit.\n\n");
    printf("=================================\n\n");



    /* Initialize SDL */
    UI *ui = ui_init(WINDOW_WIDTH, WINDOW_HEIGHT, 
            "Image Preprocessing - Grid Detection");
    if (ui == NULL) {
        errx(EXIT_FAILURE, "Unable to initialize interface");
    }
    
    /* Load and convert to grayscale */
    SDL_Surface *original = load_image(argv[1]);
    if (original == NULL) {
        ui_destroy(ui);
        errx(EXIT_FAILURE, "Unable to load image: %s", argv[1]);
    }
    
    SDL_Surface *grayscale = convert_to_grayscale(original);
    SDL_FreeSurface(original);
    if (grayscale == NULL) {
        ui_destroy(ui);
        errx(EXIT_FAILURE, "Unable to convert to grayscale");
    }
    
    /* Display initial image */
    SDL_Surface *display_image = SDL_ConvertSurface(grayscale, 
            grayscale->format, 0);
    if (display_image == NULL) {
        SDL_FreeSurface(grayscale);
        ui_destroy(ui);
        errx(EXIT_FAILURE, "Unable to create display surface");
    }
    
    ui_display_surface(ui, display_image);
    
    /* State variables */
    double angle = 0.0;
    SDL_Surface *rotated_image = NULL;
    Rectangle grid = {0, 0, 0, 0, 0};
    Rectangle word_list = {0, 0, 0, 0, 0};
    int detection_done = 0;
    
    printf("Press ENTER to validate rotation and detect\n");
    
    /* Main event loop */
    int running = 1;
    
    while (running) {
        EventType event = ui_handle_events();
        
        switch (event) {
            case EVENT_QUIT:
                running = 0;
                break;

            case EVENT_ROTATE_LEFT:
                angle -= 5.0;
                detection_done = 0;
                if (rotated_image) SDL_FreeSurface(rotated_image);
                rotated_image = rotate_surface(grayscale, angle);
                if (rotated_image == NULL)
                    errx(EXIT_FAILURE, "Unable to rotate surface");
                if (display_image != grayscale)
                    SDL_FreeSurface(display_image);
                display_image = SDL_ConvertSurface(rotated_image,
                        rotated_image->format, 0);
                ui_display_surface(ui, display_image);
                break;

            case EVENT_ROTATE_RIGHT:
                angle += 5.0;
                detection_done = 0;
                if (rotated_image) SDL_FreeSurface(rotated_image);
                rotated_image = rotate_surface(grayscale, angle);
                if (rotated_image == NULL)
                    errx(EXIT_FAILURE, "Unable to rotate surface");
                if (display_image != grayscale)
                    SDL_FreeSurface(display_image);
                display_image = SDL_ConvertSurface(rotated_image,
                        rotated_image->format, 0);
                ui_display_surface(ui, display_image);
                break;

            case EVENT_ROTATE_SMALL_LEFT:
                angle -= 1.0;
                detection_done = 0;
                if (rotated_image) SDL_FreeSurface(rotated_image);
                rotated_image = rotate_surface(grayscale, angle);
                if (rotated_image == NULL)
                    errx(EXIT_FAILURE, "Unable to rotate surface");
                if (display_image != grayscale)
                    SDL_FreeSurface(display_image);
                display_image = SDL_ConvertSurface(rotated_image,
                        rotated_image->format, 0);
                ui_display_surface(ui, display_image);
                break;

            case EVENT_ROTATE_SMALL_RIGHT:
                angle += 1.0;
                detection_done = 0;
                if (rotated_image) SDL_FreeSurface(rotated_image);
                rotated_image = rotate_surface(grayscale, angle);
                if (rotated_image == NULL)
                    errx(EXIT_FAILURE, "Unable to rotate surface");
                if (display_image != grayscale)
                    SDL_FreeSurface(display_image);
                display_image = SDL_ConvertSurface(rotated_image,
                        rotated_image->format, 0);
                ui_display_surface(ui, display_image);
                break;

            case EVENT_RESET:
                angle = 0.0;
                detection_done = 0;
                if (rotated_image) SDL_FreeSurface(rotated_image);
                rotated_image = NULL;
                if (display_image != grayscale)
                    SDL_FreeSurface(display_image);
                display_image = SDL_ConvertSurface(grayscale,
                        grayscale->format, 0);
                ui_display_surface(ui, display_image);
                break;

            case EVENT_PROCESS:
                /* ENTER: Detect regions */
                SDL_Surface *detect_on = rotated_image ? 
                        rotated_image : grayscale;
                grid = detect_grid(detect_on);
                word_list = detect_word_list(detect_on, grid);
                detection_done = 1;
                if (display_image != grayscale && 
                        display_image != rotated_image) {
                    SDL_FreeSurface(display_image);
                }
                display_image = redraw_detections(detect_on, 
                        grid, word_list);
                ui_display_surface(ui, display_image);
                printf("Press CTRL+S to validate and save\n");
                break;

            case EVENT_SAVE:
                /* CTRL+S: Save and quit */
                if (!detection_done) {
                    break;
                }

                if (save_image("output_detected.png", display_image) != 0)
                    errx(EXIT_FAILURE, "Unable to save image");
                save_coordinates("coordinates.txt", grid, word_list);

                printf("\n=== DETECTION RESULTS ===\n");

                if (grid.found) {
                    printf("\nGRID DETECTED:\n");
                    printf("Top-left corner     : (%d, %d)\n", grid.x, grid.y);
                    printf("Top-right corner    : (%d, %d)\n", grid.x + 
                            grid.width, grid.y);
                    printf("Bottom-right corner : (%d, %d)\n", grid.x +
                            grid.width, grid.y + grid.height);
                    printf("Bottom-left corner  : (%d, %d)\n", grid.x, 
                            grid.y + grid.height);
                    printf("Grid size           : width=%d, height=%d\n", 
                            grid.width, grid.height);
                } else {
                    printf("\nGRID: Not found\n");
                }

                if (word_list.found) {
                    printf("\nWORD LIST DETECTED:\n");
                    printf("Top-left corner     : (%d, %d)\n", word_list.x,
                            word_list.y);
                    printf("Top-right corner    : (%d, %d)\n", word_list.x +
                            word_list.width, word_list.y);
                    printf("Bottom-right corner : (%d, %d)\n", word_list.x +
                            word_list.width, word_list.y + word_list.height);
                    printf("Bottom-left corner  : (%d, %d)\n", word_list.x,
                            word_list.y + word_list.height);
                    printf("Word list size      : width=%d, height=%d\n",
                            word_list.width, word_list.height);
                } else {
                    printf("\nWORD LIST: Not found\n");
                }

                printf("\nCoordinates saved to 'coordinates.txt'\n");
                printf("Processed image saved to 'output_detected.png'\n\n");

                running = 0;
                break;

            case EVENT_NONE:
                break;
        }

        SDL_Delay(10);
    }

    /* Cleanup */
    if (rotated_image) SDL_FreeSurface(rotated_image);
    if (display_image != grayscale && display_image != rotated_image)
        SDL_FreeSurface(display_image);
    SDL_FreeSurface(grayscale);
    ui_destroy(ui);
    
    return 0;
}
