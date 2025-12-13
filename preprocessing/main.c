#include <stdio.h>
#include <stdlib.h>
#include <err.h>
#include "ui.h"
#include "loader.h"
#include "grayscale.h"
#include "rotation.h"
#include "grilledetect.h" 
#include "filter.h"       
#include "contrast.h"     

#define WINDOW_WIDTH 1200
#define WINDOW_HEIGHT 900

// this function writes the position of the boxes in a text file
// it saves the coordinates of the grid and the word list
void save_coordinates(const char *filename, Rectangle grid, 
                      Rectangle word_list) {
    FILE *f = fopen(filename, "w");
    if (f == NULL) errx(EXIT_FAILURE, "Error: cannot create %s", filename);

    fprintf(f, "# Grid and Word List Coordinates\n");

    // write grid numbers if found
    if (grid.found) {
        fprintf(f, "GRID\n%d %d\n%d %d\n%d %d\n%d %d\n\n",
                grid.x, grid.y,
                grid.x + grid.width, grid.y,
                grid.x + grid.width, grid.y + grid.height,
                grid.x, grid.y + grid.height);
    } else {
        fprintf(f, "GRID\nNOT_FOUND\n\n");
    }

    // write word list numbers if found
    if (word_list.found) {
        fprintf(f, "WORD_LIST\n%d %d\n%d %d\n%d %d\n%d %d\n\n",
                word_list.x, word_list.y,
                word_list.x + word_list.width, word_list.y,
                word_list.x + word_list.width, word_list.y + word_list.height,
                word_list.x, word_list.y + word_list.height);
    } else {
        fprintf(f, "WORD_LIST\nNOT_FOUND\n\n");
    }
    fclose(f);
}

// helper to draw a thick colored line around the detected area
// we draw 4 rectangles to make the borders
void draw_rectangle(SDL_Surface *surface, Rectangle rect,
                    Uint8 r, Uint8 g, Uint8 b) {
    if (!surface) return;
    Uint32 color = SDL_MapRGB(surface->format, r, g, b);
    int thickness = 4; 

    // top line
    SDL_Rect top = {rect.x, rect.y, rect.width, thickness};
    SDL_FillRect(surface, &top, color);

    // bottom line
    SDL_Rect bottom = {rect.x, rect.y + rect.height - thickness,
                       rect.width, thickness};
    SDL_FillRect(surface, &bottom, color);

    // left line
    SDL_Rect left = {rect.x, rect.y, thickness, rect.height};
    SDL_FillRect(surface, &left, color);

    // right line
    SDL_Rect right = {rect.x + rect.width - thickness, rect.y,
                      thickness, rect.height};
    SDL_FillRect(surface, &right, color);
}

// takes the image and paints the result boxes on top of it
SDL_Surface* redraw_detections(SDL_Surface *base, 
                               Rectangle grid, Rectangle word_list) {
    SDL_Surface *result = SDL_ConvertSurface(base, base->format, 0);
    if (!result) errx(EXIT_FAILURE, "Error creating surface copy");
    
    // paint the grid in pink
    if (grid.found) {
        draw_rectangle(result, grid, 255, 20, 147); 
    }
    // paint the word list in violet
    if (word_list.found) {
        draw_rectangle(result, word_list, 138, 43, 226); 
    }
    return result;
}

int main(int argc, char *argv[]) {
    // check if the user gave an image path
    if (argc != 2) errx(EXIT_FAILURE, "Usage: %s <image_path>", argv[0]);

    printf("\n=== IMAGE GRID DETECTION TOOL ===\n");
    printf("Controls: ARROWS (Rotate), ENTER (Process), S (Save), Q (Quit)\n");

    // start the graphical interface
    UI *ui = ui_init(WINDOW_WIDTH, WINDOW_HEIGHT, "Grid Detection");
    if (!ui) errx(EXIT_FAILURE, "UI Init failed");
    
    SDL_Surface *original = load_image(argv[1]);
    if (!original) errx(EXIT_FAILURE, "Load image failed");
    
    // step 1 turn image to gray because color is not needed
    SDL_Surface *grayscale = convert_to_grayscale(original);
    SDL_FreeSurface(original);
    if (!grayscale) errx(EXIT_FAILURE, "Grayscale failed");

    // intelligent filter pipeline
    // we measure noise to decide how to clean the image
    double noise = detect_noise_level(grayscale);
    printf(" > Detected Noise Level: %.2f\n", noise);

    SDL_Surface *processed = NULL;

    // if noise is low we assume it is dirty so we clean hard
    if (noise < 7.0) {
        printf(" > Noisy Image (>7.0). Applying Deep Clean.\n");
        
        // 1 remove shadows and dark spots
        SDL_Surface *temp = apply_adaptive_threshold(grayscale, 21, 15);
        if (!temp) errx(EXIT_FAILURE, "Threshold failed");

        // 2 remove small dots like salt and pepper
        // this is important to get clean boxes later
        processed = smart_remove_noise(temp);
        
        SDL_FreeSurface(temp);
    } else {
        printf(" > Clean Image. Applying Gamma.\n");
        // just adjust brightness if image is already clean
        processed = apply_gamma(grayscale, 1.5);
    }

    if (!processed) errx(EXIT_FAILURE, "Filtering failed");
    SDL_FreeSurface(grayscale);
    
    // gray is our base image for calculations
    SDL_Surface *gray = processed; 

    // show the starting image
    SDL_Surface *display_image = SDL_ConvertSurface(gray, gray->format, 0);
    ui_display_surface(ui, display_image);
    
    double angle = 0.0;
    SDL_Surface *rotated_image = NULL;
    Rectangle grid = {0, 0, 0, 0, 0};
    Rectangle word_list = {0, 0, 0, 0, 0};
    int detection_done = 0;
    int running = 1;
    
    // main loop that stays open until we quit
    while (running) {
        // check what the user did on keyboard or mouse
        EventType event = ui_handle_events();
        
        switch (event) {
            case EVENT_QUIT: running = 0; break;

            // manual rotation keys
            case EVENT_ROTATE_LEFT:
            case EVENT_ROTATE_RIGHT:
            case EVENT_ROTATE_SMALL_LEFT:
            case EVENT_ROTATE_SMALL_RIGHT:
                detection_done = 0; 
                // adjust angle based on key press
                if (event == EVENT_ROTATE_LEFT) angle -= 5.0;
                if (event == EVENT_ROTATE_RIGHT) angle += 5.0;
                if (event == EVENT_ROTATE_SMALL_LEFT) angle -= 1.0;
                if (event == EVENT_ROTATE_SMALL_RIGHT) angle += 1.0;

                if (rotated_image) SDL_FreeSurface(rotated_image);
                // we rotate the original gray image
                rotated_image = rotate_surface(gray, angle);
                
                // update display
                if (display_image != gray) SDL_FreeSurface(display_image);
                display_image = SDL_ConvertSurface(rotated_image,
                                                   rotated_image->format, 0);
                ui_display_surface(ui, display_image);
                break;

            case EVENT_RESET:
                // put everything back to zero
                angle = 0.0;
                detection_done = 0;
                if (rotated_image) SDL_FreeSurface(rotated_image);
                rotated_image = NULL;
                if (display_image != gray) SDL_FreeSurface(display_image);
                display_image = SDL_ConvertSurface(gray, gray->format, 0);
                ui_display_surface(ui, display_image);
                break;

            case EVENT_PROCESS:
                {
                    printf("Processing...\n");
                    SDL_Surface *source = rotated_image ? rotated_image : gray;
                    
                    // automatic rotation to fix crooked images
                    double skew = 0.0;
                    SDL_Surface *new_rot = auto_rotate_image(source, &skew);
                    
                    if (new_rot) {
                        if (rotated_image && rotated_image != source)
                            SDL_FreeSurface(rotated_image);
                        rotated_image = new_rot;
                        angle += skew;
                        
                        // show the auto rotated image
                        if (display_image != gray)
                             SDL_FreeSurface(display_image);
                        display_image = SDL_ConvertSurface(rotated_image,
                                                          
                                rotated_image->format, 0);
                        ui_display_surface(ui, display_image);
                    } else if (!rotated_image) {
                        rotated_image = SDL_ConvertSurface(gray,
                                                           gray->format, 0);
                    }
                    
                    printf("Detecting grid and word list...\n");
                    // find the puzzle grid
                    grid = detect_grid(rotated_image);
                    // find the list of words using the grid position
                    word_list = detect_word_list(rotated_image, grid);
                    
                    if (display_image != gray && display_image !=
                            rotated_image)
                        SDL_FreeSurface(display_image);
                    // draw the result boxes
                    display_image = redraw_detections(rotated_image,
                                                      grid, word_list);
                    ui_display_surface(ui, display_image);
                    detection_done = 1;
                    printf("Done.\n");
                }
                break;

            case EVENT_SAVE:
                if (!detection_done) {
                    printf("Press ENTER to detect first.\n");
                    break;
                }
                // save the image with boxes and the text file with numbers
                save_image("output_detected.png", display_image);
                save_coordinates("coordinates.txt", grid, word_list);
                printf("Saved results.\n");
                running = 0;
                break;

            case EVENT_NONE: break;
        }
        SDL_Delay(10);
    }

    // clean up memory before leaving
    if (rotated_image) SDL_FreeSurface(rotated_image);
    if (display_image != gray && display_image != rotated_image)
        SDL_FreeSurface(display_image);
    SDL_FreeSurface(gray);
    ui_destroy(ui);
    
    return 0;
}
