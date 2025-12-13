#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>

#define WINDOW_WIDTH 1024
#define WINDOW_HEIGHT 768
#define WINDOW_TITLE "OCR Word Search Solver"

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *image_texture;
    int running;
    int image_loaded;
    int image_width;
    int image_height;
    float zoom;
    int offset_x;
    int offset_y;
} App;

// Initialize SDL and create window
int init_app(App *app) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        return 0;
    }

    // Initialize SDL_image for loading various image formats
    int img_flags = IMG_INIT_PNG | IMG_INIT_JPG;
    if (!(IMG_Init(img_flags) & img_flags)) {
        fprintf(stderr, "SDL_image initialization failed: %s\n",
                IMG_GetError());
        SDL_Quit();
        return 0;
    }

    app->window = SDL_CreateWindow(
        WINDOW_TITLE,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!app->window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        IMG_Quit();
        SDL_Quit();
        return 0;
    }

    app->renderer = SDL_CreateRenderer(
        app->window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!app->renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(app->window);
        IMG_Quit();
        SDL_Quit();
        return 0;
    }

    app->image_texture = NULL;
    app->running = 1;
    app->image_loaded = 0;
    app->zoom = 1.0f;
    app->offset_x = 0;
    app->offset_y = 0;

    return 1;
}

// Load image file
int load_image(App *app, const char *filename) {
    // Free previous texture if exists
    if (app->image_texture) {
        SDL_DestroyTexture(app->image_texture);
        app->image_texture = NULL;
    }

    SDL_Surface *surface = IMG_Load(filename);
    if (!surface) {
        fprintf(stderr, "Failed to load image %s: %s\n",
                filename, IMG_GetError());
        return 0;
    }

    app->image_texture = SDL_CreateTextureFromSurface(app->renderer, surface);
    app->image_width = surface->w;
    app->image_height = surface->h;

    SDL_FreeSurface(surface);

    if (!app->image_texture) {
        fprintf(stderr, "Failed to create texture: %s\n", SDL_GetError());
        return 0;
    }

    app->image_loaded = 1;
    app->zoom = 1.0f;
    app->offset_x = 0;
    app->offset_y = 0;

    printf("Image loaded: %dx%d\n", app->image_width, app->image_height);
    return 1;
}

// Handle keyboard and mouse events
void handle_events(App *app) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                app->running = 0;
                break;

            case SDL_KEYDOWN:
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                    case SDLK_q:
                        app->running = 0;
                        break;

                    case SDLK_PLUS:
                    case SDLK_KP_PLUS:
                    case SDLK_EQUALS:
                        if (app->image_loaded && app->zoom < 5.0f) {
                            app->zoom *= 1.2f;
                        }
                        break;

                    case SDLK_MINUS:
                    case SDLK_KP_MINUS:
                        if (app->image_loaded && app->zoom > 0.2f) {
                            app->zoom /= 1.2f;
                        }
                        break;

                    case SDLK_0:
                        if (app->image_loaded) {
                            app->zoom = 1.0f;
                            app->offset_x = 0;
                            app->offset_y = 0;
                        }
                        break;

                    case SDLK_LEFT:
                        app->offset_x -= 50;
                        break;

                    case SDLK_RIGHT:
                        app->offset_x += 50;
                        break;

                    case SDLK_UP:
                        app->offset_y -= 50;
                        break;

                    case SDLK_DOWN:
                        app->offset_y += 50;
                        break;
                }
                break;

            case SDL_MOUSEWHEEL:
                if (app->image_loaded) {
                    if (event.wheel.y > 0 && app->zoom < 5.0f) {
                        app->zoom *= 1.1f;
                    } else if (event.wheel.y < 0 && app->zoom > 0.2f) {
                        app->zoom /= 1.1f;
                    }
                }
                break;
        }
    }
}

// Render the application
void render(App *app) {
    // Clear screen with dark gray
    SDL_SetRenderDrawColor(app->renderer, 45, 45, 45, 255);
    SDL_RenderClear(app->renderer);

    if (app->image_loaded && app->image_texture) {
        // Calculate centered position
        int scaled_width = (int)(app->image_width * app->zoom);
        int scaled_height = (int)(app->image_height * app->zoom);

        int x = (WINDOW_WIDTH - scaled_width) / 2 + app->offset_x;
        int y = (WINDOW_HEIGHT - scaled_height) / 2 + app->offset_y;

        SDL_Rect dest_rect = {x, y, scaled_width, scaled_height};
        SDL_RenderCopy(app->renderer, app->image_texture, NULL, &dest_rect);
    } else {
        // Display instructions when no image is loaded
        // (In a real app, you'd use SDL_ttf for text rendering)
    }

    SDL_RenderPresent(app->renderer);
}

// Cleanup and free resources
void cleanup_app(App *app) {
    if (app->image_texture) {
        SDL_DestroyTexture(app->image_texture);
    }
    if (app->renderer) {
        SDL_DestroyRenderer(app->renderer);
    }
    if (app->window) {
        SDL_DestroyWindow(app->window);
    }
    IMG_Quit();
    SDL_Quit();
}

// Print usage instructions
void print_usage(void) {
    printf("=== OCR Word Search Solver ===\n");
    printf("Usage:\n");
    printf("  ./main [image_file]\n\n");
    printf("Controls:\n");
    printf("  Mouse Wheel  : Zoom in/out\n");
    printf("  +/-          : Zoom in/out\n");
    printf("  0            : Reset zoom\n");
    printf("  Arrow Keys   : Pan image\n");
    printf("  Q/ESC        : Quit\n\n");
}

int main(int argc, char *argv[]) {
    App app;

    print_usage();

    if (!init_app(&app)) {
        fprintf(stderr, "Failed to initialize application\n");
        return 1;
    }

    // Load image if provided as argument
    if (argc > 1) {
        if (!load_image(&app, argv[1])) {
            fprintf(stderr, "Warning: Could not load image %s\n", argv[1]);
        }
    }

    // Main loop
    while (app.running) {
        handle_events(&app);
        render(&app);
        SDL_Delay(16); // ~60 FPS
    }

    cleanup_app(&app);
    printf("Application closed successfully\n");

    return 0;
}
