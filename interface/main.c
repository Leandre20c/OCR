/*
 * OCR Word Search Solver - Main Interface
 * EPITA S3 Project 2024/2025
 *
 * This program provides a graphical interface using SDL2 to load
 * and display word search grid images.
 *
 * Features:
 * - Load images via file browser or command line
 * - Zoom and pan functionality
 * - Interactive file selection
 */

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

/* Window and UI constants */
#define WINDOW_WIDTH 1024
#define WINDOW_HEIGHT 768
#define WINDOW_TITLE "OCR Word Search Solver"
#define BUTTON_HEIGHT 40
#define BUTTON_MARGIN 10
#define MAX_FILES 100

/* Button structure for UI elements */
typedef struct {
    SDL_Rect rect;      /* Position and size of button */
    char text[256];     /* Button label text */
    int hovered;        /* 1 if mouse is over button, 0 otherwise */
} Button;

/* File entry for file browser */
typedef struct {
    char filename[256]; /* Name of the file */
    char path[512];     /* Full path to the file */
} FileEntry;

/* Main application state */
typedef struct {
    SDL_Window *window;         /* Main window */
    SDL_Renderer *renderer;     /* Renderer for drawing */
    SDL_Texture *image_texture; /* Currently loaded image */
    TTF_Font *font;             /* Font for text rendering */
    int running;                /* 1 if app is running, 0 to quit */
    int image_loaded;           /* 1 if an image is loaded */
    int image_width;            /* Width of loaded image */
    int image_height;           /* Height of loaded image */
    float zoom;                 /* Current zoom level (1.0 = 100%) */
    int offset_x;               /* Pan offset X */
    int offset_y;               /* Pan offset Y */
    Button open_button;         /* "Open Image" button */
    Button solve_button;        /* "Solve" button */
    int show_file_browser;      /* 1 if file browser is visible */
    FileEntry files[MAX_FILES]; /* List of available image files */
    int file_count;             /* Number of files found */
    int selected_file;          /* Index of currently selected file */
    int scroll_offset;          /* Scroll position in file browser */
    int solving;                /* 1 if solving is in progress */
} App;

/*
 * Initialize SDL subsystems and create the main window
 *
 * Parameters:
 *   app: Pointer to App structure to initialize
 *
 * Returns:
 *   1 on success, 0 on failure
 */
int init_app(App *app) {
    /* Initialize SDL video subsystem */
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL initialization failed: %s\n",
                SDL_GetError());
        return 0;
    }

    /* Initialize SDL_ttf for text rendering */
    if (TTF_Init() < 0) {
        fprintf(stderr, "TTF initialization failed: %s\n",
                TTF_GetError());
        SDL_Quit();
        return 0;
    }

    /* Initialize SDL_image for loading PNG/JPG files */
    int img_flags = IMG_INIT_PNG | IMG_INIT_JPG;
    if (!(IMG_Init(img_flags) & img_flags)) {
        fprintf(stderr, "SDL_image initialization failed: %s\n",
                IMG_GetError());
        TTF_Quit();
        SDL_Quit();
        return 0;
    }

    /* Create the main window */
    app->window = SDL_CreateWindow(
        WINDOW_TITLE,
        SDL_WINDOWPOS_CENTERED,     /* Center horizontally */
        SDL_WINDOWPOS_CENTERED,     /* Center vertically */
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!app->window) {
        fprintf(stderr, "Window creation failed: %s\n",
                SDL_GetError());
        IMG_Quit();
        TTF_Quit();
        SDL_Quit();
        return 0;
    }

    /* Create renderer for drawing to the window */
    app->renderer = SDL_CreateRenderer(
        app->window,
        -1,  /* Use first available rendering driver */
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!app->renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n",
                SDL_GetError());
        SDL_DestroyWindow(app->window);
        IMG_Quit();
        TTF_Quit();
        SDL_Quit();
        return 0;
    }

    /* Try to load fonts (local first, then system fonts) */
    const char *font_paths[] = {
        /* Local fonts (in current directory) */
        "./DejaVuSans.ttf",
        "./fonts/DejaVuSans.ttf",
        "./DejaVuSans-Bold.ttf",
        "./fonts/DejaVuSans-Bold.ttf",
        "./Arial.ttf",
        "./fonts/Arial.ttf",
        /* System fonts */
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        NULL
    };
    
    app->font = NULL;
    for (int i = 0; font_paths[i] != NULL; i++) {
        app->font = TTF_OpenFont(font_paths[i], 18);
        if (app->font) {
            printf("Loaded font: %s\n", font_paths[i]);
            break;
        }
    }
    
    if (!app->font) {
        fprintf(stderr, "Warning: No font found. Text will not display.\n");
        fprintf(stderr, "Tried local and system font paths.\n");
        fprintf(stderr, "Place a .ttf font in the current directory.\n");
    }

    /* Initialize application state */
    app->image_texture = NULL;
    app->running = 1;
    app->image_loaded = 0;
    app->zoom = 1.0f;               /* Start at 100% zoom */
    app->offset_x = 0;
    app->offset_y = 0;
    app->show_file_browser = 0;     /* File browser closed by default */
    app->file_count = 0;
    app->selected_file = -1;        /* No file selected */
    app->scroll_offset = 0;
    app->solving = 0;               /* Not solving initially */

    /* Setup "Open Image" button */
    app->open_button.rect.x = BUTTON_MARGIN;
    app->open_button.rect.y = BUTTON_MARGIN;
    app->open_button.rect.w = 150;
    app->open_button.rect.h = BUTTON_HEIGHT;
    strcpy(app->open_button.text, "Open Image");
    app->open_button.hovered = 0;

    /* Setup "Solve" button */
    app->solve_button.rect.x = BUTTON_MARGIN + 160;
    app->solve_button.rect.y = BUTTON_MARGIN;
    app->solve_button.rect.w = 150;
    app->solve_button.rect.h = BUTTON_HEIGHT;
    strcpy(app->solve_button.text, "Solve Grid");
    app->solve_button.hovered = 0;

    return 1;
}

/*
 * Scan current directory for image files
 * Populates the files array with .png, .jpg, .jpeg, .bmp files
 *
 * Parameters:
 *   app: Pointer to App structure
 */
void load_file_list(App *app) {
    DIR *dir;
    struct dirent *entry;

    app->file_count = 0;

    /* Open current directory */
    dir = opendir(".");

    if (!dir) {
        return;
    }

    /* Read all directory entries */
    while ((entry = readdir(dir)) != NULL &&
           app->file_count < MAX_FILES) {
        /* Get file extension */
        char *ext = strrchr(entry->d_name, '.');

        /* Check if file has an image extension */
        if (ext && (strcmp(ext, ".png") == 0 ||
                    strcmp(ext, ".jpg") == 0 ||
                    strcmp(ext, ".jpeg") == 0 ||
                    strcmp(ext, ".bmp") == 0 ||
                    strcmp(ext, ".PNG") == 0 ||
                    strcmp(ext, ".JPG") == 0)) {
            /* Add file to list */
            strncpy(app->files[app->file_count].filename,
                    entry->d_name, 255);
            strncpy(app->files[app->file_count].path,
                    entry->d_name, 511);
            app->file_count++;
        }
    }

    closedir(dir);
}

/*
 * Load an image file and create a texture from it
 *
 * Parameters:
 *   app: Pointer to App structure
 *   filename: Path to the image file to load
 *
 * Returns:
 *   1 on success, 0 on failure
 */
int load_image(App *app, const char *filename) {
    /* Free previous texture if it exists */
    if (app->image_texture) {
        SDL_DestroyTexture(app->image_texture);
        app->image_texture = NULL;
    }

    /* Load image file into a surface */
    SDL_Surface *surface = IMG_Load(filename);
    if (!surface) {
        fprintf(stderr, "Failed to load image %s: %s\n",
                filename, IMG_GetError());
        return 0;
    }

    /* Create texture from surface for GPU rendering */
    app->image_texture = SDL_CreateTextureFromSurface(
        app->renderer, surface);

    /* Store image dimensions */
    app->image_width = surface->w;
    app->image_height = surface->h;

    /* Free the surface (no longer needed) */
    SDL_FreeSurface(surface);

    if (!app->image_texture) {
        fprintf(stderr, "Failed to create texture: %s\n",
                SDL_GetError());
        return 0;
    }

    /* Reset view settings */
    app->image_loaded = 1;
    app->zoom = 1.0f;
    app->offset_x = 0;
    app->offset_y = 0;
    app->show_file_browser = 0;  /* Close file browser after loading */

    printf("Image loaded: %s (%dx%d)\n",
           filename, app->image_width, app->image_height);
    return 1;
}

/*
 * Check if a point (x, y) is inside a button
 *
 * Parameters:
 *   btn: Pointer to Button structure
 *   x: X coordinate of point
 *   y: Y coordinate of point
 *
 * Returns:
 *   1 if point is inside button, 0 otherwise
 */
int point_in_button(Button *btn, int x, int y) {
    return x >= btn->rect.x && x <= btn->rect.x + btn->rect.w &&
           y >= btn->rect.y && y <= btn->rect.y + btn->rect.h;
}

/*
 * Process all pending SDL events (keyboard, mouse, etc.)
 *
 * Parameters:
 *   app: Pointer to App structure
 */
void handle_events(App *app) {
    SDL_Event event;
    int mouse_x, mouse_y;

    /* Process all events in the queue */
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            /* User closed the window */
            case SDL_QUIT:
                app->running = 0;
                break;

            /* Keyboard key was pressed */
            case SDL_KEYDOWN:
                switch (event.key.keysym.sym) {
                    /* ESC key: close browser or quit */
                    case SDLK_ESCAPE:
                        if (app->show_file_browser) {
                            app->show_file_browser = 0;
                        } else {
                            app->running = 0;
                        }
                        break;

                    /* Q key: quit application */
                    case SDLK_q:
                        app->running = 0;
                        break;

                    /* O key: toggle file browser */
                    case SDLK_o:
                        app->show_file_browser =
                            !app->show_file_browser;
                        if (app->show_file_browser) {
                            load_file_list(app);
                        }
                        break;

                    /* Plus key: zoom in */
                    case SDLK_PLUS:
                    case SDLK_KP_PLUS:
                    case SDLK_EQUALS:
                        if (app->image_loaded && app->zoom < 5.0f) {
                            app->zoom *= 1.2f;
                        }
                        break;

                    /* Minus key: zoom out */
                    case SDLK_MINUS:
                    case SDLK_KP_MINUS:
                        if (app->image_loaded && app->zoom > 0.2f) {
                            app->zoom /= 1.2f;
                        }
                        break;

                    /* 0 key: reset zoom to 100% */
                    case SDLK_0:
                        if (app->image_loaded) {
                            app->zoom = 1.0f;
                            app->offset_x = 0;
                            app->offset_y = 0;
                        }
                        break;

                    /* Left arrow: pan left */
                    case SDLK_LEFT:
                        app->offset_x -= 50;
                        break;

                    /* Right arrow: pan right */
                    case SDLK_RIGHT:
                        app->offset_x += 50;
                        break;

                    /* Up arrow: pan up or scroll file list up */
                    case SDLK_UP:
                        if (app->show_file_browser) {
                            app->scroll_offset -= 50;
                            if (app->scroll_offset < 0)
                                app->scroll_offset = 0;
                        } else {
                            app->offset_y -= 50;
                        }
                        break;

                    /* Down arrow: pan down or scroll file list down */
                    case SDLK_DOWN:
                        if (app->show_file_browser) {
                            app->scroll_offset += 50;
                        } else {
                            app->offset_y += 50;
                        }
                        break;

                    /* Enter key: load selected file */
                    case SDLK_RETURN:
                        if (app->show_file_browser &&
                            app->selected_file >= 0) {
                            load_image(app,
                                app->files[app->selected_file].path);
                        }
                        break;
                }
                break;

            /* Mouse button was clicked */
            case SDL_MOUSEBUTTONDOWN:
                mouse_x = event.button.x;
                mouse_y = event.button.y;

                /* Check if "Open Image" button was clicked */
                if (point_in_button(&app->open_button,
                                   mouse_x, mouse_y)) {
                    app->show_file_browser =
                        !app->show_file_browser;
                    if (app->show_file_browser) {
                        load_file_list(app);
                    }
                }

                /* Check if "Solve" button was clicked */
                if (app->image_loaded &&
                    point_in_button(&app->solve_button,
                                   mouse_x, mouse_y)) {
                    /* TODO: Call solver function here */
                    printf("Solve button clicked!\n");
                    printf("TODO: Implement grid solving...\n");
                    app->solving = 1;

                    /* Placeholder: simulate solving delay */
                    SDL_Delay(500);
                    app->solving = 0;
                }

                /* Check if a file in the browser was clicked */
                if (app->show_file_browser) {
                    int list_y = 100;
                    for (int i = 0; i < app->file_count; i++) {
                        /* Calculate Y position of this file item */
                        int item_y = list_y + i * 35 -
                                    app->scroll_offset;

                        /* Only process visible items */
                        if (item_y > 90 && item_y < WINDOW_HEIGHT) {
                            SDL_Rect item_rect = {
                                200, item_y, 600, 30
                            };

                            /* Check if click was on this item */
                            if (mouse_x >= item_rect.x &&
                                mouse_x <= item_rect.x + item_rect.w &&
                                mouse_y >= item_rect.y &&
                                mouse_y <= item_rect.y + item_rect.h) {
                                /* Double-click loads the image */
                                if (event.button.clicks == 2) {
                                    load_image(app,
                                        app->files[i].path);
                                } else {
                                    /* Single-click selects the file */
                                    app->selected_file = i;
                                }
                            }
                        }
                    }
                }
                break;

            /* Mouse was moved */
            case SDL_MOUSEMOTION:
                mouse_x = event.motion.x;
                mouse_y = event.motion.y;

                /* Update button hover states */
                app->open_button.hovered =
                    point_in_button(&app->open_button,
                                   mouse_x, mouse_y);

                app->solve_button.hovered =
                    app->image_loaded &&
                    point_in_button(&app->solve_button,
                                   mouse_x, mouse_y);

                /* Update file selection based on mouse position */
                if (app->show_file_browser) {
                    app->selected_file = -1;
                    int list_y = 100;
                    for (int i = 0; i < app->file_count; i++) {
                        int item_y = list_y + i * 35 -
                                    app->scroll_offset;
                        if (item_y > 90 && item_y < WINDOW_HEIGHT) {
                            SDL_Rect item_rect = {
                                200, item_y, 600, 30
                            };
                            if (mouse_x >= item_rect.x &&
                                mouse_x <= item_rect.x + item_rect.w &&
                                mouse_y >= item_rect.y &&
                                mouse_y <= item_rect.y + item_rect.h) {
                                app->selected_file = i;
                            }
                        }
                    }
                }
                break;

            /* Mouse wheel was scrolled */
            case SDL_MOUSEWHEEL:
                if (app->show_file_browser) {
                    /* Scroll file list */
                    app->scroll_offset -= event.wheel.y * 30;
                    if (app->scroll_offset < 0)
                        app->scroll_offset = 0;
                } else if (app->image_loaded) {
                    /* Zoom image */
                    if (event.wheel.y > 0 && app->zoom < 5.0f) {
                        app->zoom *= 1.1f;  /* Zoom in */
                    } else if (event.wheel.y < 0 &&
                               app->zoom > 0.2f) {
                        app->zoom /= 1.1f;  /* Zoom out */
                    }
                }
                break;
        }
    }
}

/*
 * Draw a button on the screen
 *
 * Parameters:
 *   app: Pointer to App structure
 *   btn: Pointer to Button to draw
 *   enabled: 1 if button is clickable, 0 if disabled
 */
void draw_button_ex(App *app, Button *btn, int enabled) {
    SDL_Color bg_color;

    if (!enabled) {
        /* Disabled button: dark gray */
        bg_color = (SDL_Color){60, 60, 60, 255};
    } else if (btn->hovered) {
        /* Hovered button: light blue */
        bg_color = (SDL_Color){100, 150, 255, 255};
    } else {
        /* Normal button: dark blue */
        bg_color = (SDL_Color){70, 120, 200, 255};
    }

    /* Draw filled rectangle for button background */
    SDL_SetRenderDrawColor(app->renderer,
        bg_color.r, bg_color.g, bg_color.b, bg_color.a);
    SDL_RenderFillRect(app->renderer, &btn->rect);

    /* Draw border (white if enabled, gray if disabled) */
    if (enabled) {
        SDL_SetRenderDrawColor(app->renderer, 255, 255, 255, 255);
    } else {
        SDL_SetRenderDrawColor(app->renderer, 100, 100, 100, 255);
    }
    SDL_RenderDrawRect(app->renderer, &btn->rect);

    /* Render button text if font is available */
    if (app->font) {
        SDL_Color text_color = enabled ?
            (SDL_Color){255, 255, 255, 255} :   /* White if enabled */
            (SDL_Color){120, 120, 120, 255};    /* Gray if disabled */

        /* Render text to a surface */
        SDL_Surface *text_surface = TTF_RenderText_Blended(
            app->font, btn->text, text_color);

        if (text_surface) {
            /* Create texture from text surface */
            SDL_Texture *text_texture =
                SDL_CreateTextureFromSurface(app->renderer,
                                            text_surface);
            if (text_texture) {
                /* Center text in button */
                SDL_Rect text_rect = {
                    btn->rect.x + (btn->rect.w -
                                  text_surface->w) / 2,
                    btn->rect.y + (btn->rect.h -
                                  text_surface->h) / 2,
                    text_surface->w,
                    text_surface->h
                };

                /* Draw text */
                SDL_RenderCopy(app->renderer, text_texture,
                              NULL, &text_rect);
                SDL_DestroyTexture(text_texture);
            }
            SDL_FreeSurface(text_surface);
        }
    }
}

/*
 * Draw a button on the screen (enabled by default)
 */
void draw_button(App *app, Button *btn) {
    draw_button_ex(app, btn, 1);
}

/*
 * Draw the file browser overlay
 *
 * Parameters:
 *   app: Pointer to App structure
 */
void draw_file_browser(App *app) {
    /* Define browser window area */
    SDL_Rect browser_rect = {150, 80,
                             WINDOW_WIDTH - 300,
                             WINDOW_HEIGHT - 160};

    /* Draw semi-transparent dark background */
    SDL_SetRenderDrawColor(app->renderer, 40, 40, 40, 240);
    SDL_RenderFillRect(app->renderer, &browser_rect);

    /* Draw border around browser */
    SDL_SetRenderDrawColor(app->renderer, 100, 100, 100, 255);
    SDL_RenderDrawRect(app->renderer, &browser_rect);

    if (!app->font) return;

    /* Draw title text */
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface *title_surface = TTF_RenderText_Blended(
        app->font, "Select an image:", white);
    if (title_surface) {
        SDL_Texture *title_texture =
            SDL_CreateTextureFromSurface(app->renderer,
                                        title_surface);
        if (title_texture) {
            SDL_Rect title_rect = {170, 90,
                                   title_surface->w,
                                   title_surface->h};
            SDL_RenderCopy(app->renderer, title_texture,
                          NULL, &title_rect);
            SDL_DestroyTexture(title_texture);
        }
        SDL_FreeSurface(title_surface);
    }

    /* Draw list of files */
    int list_y = 120;
    for (int i = 0; i < app->file_count; i++) {
        /* Calculate position accounting for scroll */
        int item_y = list_y + i * 35 - app->scroll_offset;

        /* Skip items that are not visible */
        if (item_y < 110 || item_y > WINDOW_HEIGHT - 100)
            continue;

        SDL_Rect item_rect = {170, item_y,
                              WINDOW_WIDTH - 340, 30};

        /* Highlight selected file */
        if (i == app->selected_file) {
            SDL_SetRenderDrawColor(app->renderer,
                                  70, 120, 200, 255);
            SDL_RenderFillRect(app->renderer, &item_rect);
        }

        /* Draw filename */
        SDL_Surface *text_surface = TTF_RenderText_Blended(
            app->font, app->files[i].filename, white);
        if (text_surface) {
            SDL_Texture *text_texture =
                SDL_CreateTextureFromSurface(app->renderer,
                                            text_surface);
            if (text_texture) {
                SDL_Rect text_rect = {180, item_y + 5,
                                     text_surface->w,
                                     text_surface->h};
                SDL_RenderCopy(app->renderer, text_texture,
                              NULL, &text_rect);
                SDL_DestroyTexture(text_texture);
            }
            SDL_FreeSurface(text_surface);
        }
    }
}

/*
 * Render the entire application
 * This function is called every frame
 *
 * Parameters:
 *   app: Pointer to App structure
 */
void render(App *app) {
    /* Clear screen with dark gray */
    SDL_SetRenderDrawColor(app->renderer, 45, 45, 45, 255);
    SDL_RenderClear(app->renderer);

    /* Draw loaded image (if any and browser is not open) */
    if (app->image_loaded && app->image_texture &&
        !app->show_file_browser) {
        /* Calculate scaled dimensions */
        int scaled_width = (int)(app->image_width * app->zoom);
        int scaled_height = (int)(app->image_height * app->zoom);

        /* Center image and apply pan offset */
        int x = (WINDOW_WIDTH - scaled_width) / 2 + app->offset_x;
        int y = (WINDOW_HEIGHT - scaled_height) / 2 + app->offset_y;

        SDL_Rect dest_rect = {x, y, scaled_width, scaled_height};
        SDL_RenderCopy(app->renderer, app->image_texture,
                       NULL, &dest_rect);

        /* Draw image info overlay */
        if (app->font) {
            SDL_Color info_color = {255, 255, 255, 255};
            char info_text[256];

            /* Zoom level */
            snprintf(info_text, sizeof(info_text),
                    "Zoom: %.0f%%", app->zoom * 100);
            SDL_Surface *zoom_surf = TTF_RenderText_Blended(
                app->font, info_text, info_color);
            if (zoom_surf) {
                SDL_Texture *zoom_tex =
                    SDL_CreateTextureFromSurface(app->renderer,
                                                zoom_surf);
                if (zoom_tex) {
                    SDL_Rect bg_rect = {
                        WINDOW_WIDTH - 180, WINDOW_HEIGHT - 80,
                        170, 70
                    };
                    SDL_SetRenderDrawColor(app->renderer,
                                          40, 40, 40, 200);
                    SDL_RenderFillRect(app->renderer, &bg_rect);

                    SDL_Rect zoom_rect = {
                        WINDOW_WIDTH - 170, WINDOW_HEIGHT - 70,
                        zoom_surf->w, zoom_surf->h
                    };
                    SDL_RenderCopy(app->renderer, zoom_tex,
                                  NULL, &zoom_rect);
                    SDL_DestroyTexture(zoom_tex);
                }
                SDL_FreeSurface(zoom_surf);
            }

            /* Image dimensions */
            snprintf(info_text, sizeof(info_text),
                    "Size: %dx%d", app->image_width,
                    app->image_height);
            SDL_Surface *size_surf = TTF_RenderText_Blended(
                app->font, info_text, info_color);
            if (size_surf) {
                SDL_Texture *size_tex =
                    SDL_CreateTextureFromSurface(app->renderer,
                                                size_surf);
                if (size_tex) {
                    SDL_Rect size_rect = {
                        WINDOW_WIDTH - 170, WINDOW_HEIGHT - 45,
                        size_surf->w, size_surf->h
                    };
                    SDL_RenderCopy(app->renderer, size_tex,
                                  NULL, &size_rect);
                    SDL_DestroyTexture(size_tex);
                }
                SDL_FreeSurface(size_surf);
            }
        }
    }

    /* Always draw the buttons */
    draw_button(app, &app->open_button);

    /* Draw solve button (disabled if no image loaded) */
    draw_button_ex(app, &app->solve_button, app->image_loaded);

    /* Show "solving" indicator if processing */
    if (app->solving && app->font) {
        SDL_Color solving_color = {255, 200, 0, 255};
        SDL_Surface *solving_surf = TTF_RenderText_Blended(
            app->font, "Solving...", solving_color);
        if (solving_surf) {
            SDL_Texture *solving_tex =
                SDL_CreateTextureFromSurface(app->renderer,
                                            solving_surf);
            if (solving_tex) {
                SDL_Rect solving_rect = {
                    BUTTON_MARGIN + 320, BUTTON_MARGIN + 10,
                    solving_surf->w, solving_surf->h
                };
                SDL_RenderCopy(app->renderer, solving_tex,
                              NULL, &solving_rect);
                SDL_DestroyTexture(solving_tex);
            }
            SDL_FreeSurface(solving_surf);
        }
    }

    /* Draw welcome text if no image is loaded */
    if (!app->image_loaded && !app->show_file_browser && app->font) {
        SDL_Color title_color = {100, 200, 255, 255};
        SDL_Color info_color = {200, 200, 200, 255};

        /* Draw main title */
        SDL_Surface *title = TTF_RenderText_Blended(
            app->font, "MAGIC WORD SEARCH SOLVER", title_color);
        if (title) {
            SDL_Texture *title_tex =
                SDL_CreateTextureFromSurface(app->renderer, title);
            if (title_tex) {
                SDL_Rect title_rect = {
                    (WINDOW_WIDTH - title->w) / 2,
                    200,
                    title->w,
                    title->h
                };
                SDL_RenderCopy(app->renderer, title_tex,
                              NULL, &title_rect);
                SDL_DestroyTexture(title_tex);
            }
            SDL_FreeSurface(title);
        }

        /* Draw subtitle */
        SDL_Surface *subtitle = TTF_RenderText_Blended(
            app->font, "EPITA S3 Project 2024/2025", info_color);
        if (subtitle) {
            SDL_Texture *subtitle_tex =
                SDL_CreateTextureFromSurface(app->renderer, subtitle);
            if (subtitle_tex) {
                SDL_Rect subtitle_rect = {
                    (WINDOW_WIDTH - subtitle->w) / 2,
                    250,
                    subtitle->w,
                    subtitle->h
                };
                SDL_RenderCopy(app->renderer, subtitle_tex,
                              NULL, &subtitle_rect);
                SDL_DestroyTexture(subtitle_tex);
            }
            SDL_FreeSurface(subtitle);
        }

        /* Draw instructions */
        const char *instructions[] = {
            "Click 'Open Image' or press 'O' to start",
            "Supports PNG, JPG, BMP formats",
            "",
            "Controls:",
            "  Mouse Wheel - Zoom",
            "  Arrow Keys - Pan",
            "  +/- - Zoom in/out",
            "  0 - Reset view"
        };

        int start_y = 320;
        for (int i = 0; i < 8; i++) {
            SDL_Surface *text = TTF_RenderText_Blended(
                app->font, instructions[i], info_color);
            if (text) {
                SDL_Texture *text_tex =
                    SDL_CreateTextureFromSurface(app->renderer, text);
                if (text_tex) {
                    SDL_Rect text_rect = {
                        (WINDOW_WIDTH - text->w) / 2,
                        start_y + i * 30,
                        text->w,
                        text->h
                    };
                    SDL_RenderCopy(app->renderer, text_tex,
                                  NULL, &text_rect);
                    SDL_DestroyTexture(text_tex);
                }
                SDL_FreeSurface(text);
            }
        }

        /* Draw decorative elements */
        SDL_SetRenderDrawColor(app->renderer, 100, 200, 255, 100);
        for (int i = 0; i < 5; i++) {
            SDL_Rect deco = {100 + i * 180, 150, 120, 3};
            SDL_RenderFillRect(app->renderer, &deco);
        }
    }

    /* Draw file browser overlay if visible */
    if (app->show_file_browser) {
        draw_file_browser(app);
    }

    /* Present everything to the screen */
    SDL_RenderPresent(app->renderer);
}

/*
 * Clean up and free all allocated resources
 *
 * Parameters:
 *   app: Pointer to App structure
 */
void cleanup_app(App *app) {
    /* Free image texture */
    if (app->image_texture) {
        SDL_DestroyTexture(app->image_texture);
    }

    /* Close font */
    if (app->font) {
        TTF_CloseFont(app->font);
    }

    /* Destroy renderer */
    if (app->renderer) {
        SDL_DestroyRenderer(app->renderer);
    }

    /* Destroy window */
    if (app->window) {
        SDL_DestroyWindow(app->window);
    }

    /* Quit SDL subsystems */
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
}

/*
 * Print usage instructions to console
 */
void print_usage(void) {
    printf("=== OCR Word Search Solver ===\n");
    printf("Usage:\n");
    printf("  ./main [image_file]\n\n");
    printf("Controls:\n");
    printf("  Click 'Open Image' or O : Open file browser\n");
    printf("  Click 'Solve Grid'      : Solve word search\n");
    printf("  Double-click file       : Load image\n");
    printf("  Mouse Wheel             : Zoom in/out or scroll\n");
    printf("  +/-                     : Zoom in/out\n");
    printf("  0                       : Reset zoom\n");
    printf("  Arrow Keys              : Pan image\n");
    printf("  ESC                     : Close browser / Quit\n");
    printf("  Q                       : Quit\n\n");
}

/*
 * Main entry point
 *
 * Parameters:
 *   argc: Number of command-line arguments
 *   argv: Array of command-line argument strings
 *
 * Returns:
 *   0 on success, 1 on failure
 */
int main(int argc, char *argv[]) {
    App app;

    /* Print usage information */
    print_usage();

    /* Initialize the application */
    if (!init_app(&app)) {
        fprintf(stderr, "Failed to initialize application\n");
        return 1;
    }

    /* Load image from command line if provided */
    if (argc > 1) {
        if (!load_image(&app, argv[1])) {
            fprintf(stderr, "Warning: Could not load image %s\n",
                    argv[1]);
        }
    }

    /* Main application loop */
    while (app.running) {
        handle_events(&app);  /* Process user input */
        render(&app);         /* Draw everything */
        SDL_Delay(16);        /* ~60 FPS (16ms per frame) */
    }

    /* Clean up and exit */
    cleanup_app(&app);
    printf("Application closed successfully\n");

    return 0;
}
