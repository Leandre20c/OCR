#include "preprocessing/ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <err.h>

UI* ui_init(int width, int height, const char *title){
    //initialize SDL
    if(SDL_Init(SDL_INIT_VIDEO) != 0) {
        errx(EXIT_FAILURE, "init failed");
        }

    //create ui's structure
    UI *ui = malloc(sizeof(UI));
    if (ui==NULL) {
        errx(EXIT_FAILURE, "allocation failed");
        SDL_Quit();
        return NULL;
    }


    //set up structure
    ui->window_width = width;
    ui->window_height = height;

    //create window
    ui->window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_SHOWN

        );

    if (ui->window == NULL) {
        errx(EXIT_FAILURE, "window creation failed");
        free(ui);
        SDL_Quit();
        return NULL;
    }
    
    //create renderer
    ui->renderer = SDL_CreateRenderer(ui->window, -1, SDL_RENDERER_ACCELERATED
            | SDL_RENDERER_PRESENTVSYNC);

    if (ui->renderer == NULL){
        errx(EXIT_FAILURE, "renderer creation failed");
        SDL_Quit();
        return NULL;
    }

    return ui;
}


//destroy ui
void ui_destroy(UI *ui) {
    if (ui) {
        if (ui->renderer) {
            SDL_DestroyRenderer(ui->renderer);
        }
        if (ui->window) {
            SDL_DestroyWindow(ui->window);
        }
        free(ui);
    }
    SDL_Quit();
}

//present the window
void ui_present(UI *ui) {
    SDL_RenderPresent(ui->renderer);
}


//clear screen
void ui_clear(UI *ui) {
    //white screen
    SDL_SetRenderDrawColor(ui->renderer, 255, 255, 255, 255);
    SDL_RenderClear(ui->renderer);
}


//display the image
void ui_display_surface(UI *ui, SDL_Surface *surface) {
    if (surface == NULL){
        errx(EXIT_FAILURE, "Surface NULL");
        return;
    }

    // Create  texture from window
    SDL_Texture *texture = SDL_CreateTextureFromSurface(ui->renderer, surface);
    if (!texture) {
        errx(EXIT_FAILURE, "Error creation texture");
        return;
    }

    // Scale the image
    float scale_w = (float)ui->window_width / surface->w;
    float scale_h = (float)ui->window_height / surface->h;
    float scale = (scale_w < scale_h) ? scale_w : scale_h;

    // reduce the surface
    if (scale > 1.0f) {
        scale = 1.0f;
    }

    // search center 
    SDL_Rect dest;
    dest.w = (int)(surface->w * scale);
    dest.h = (int)(surface->h * scale);
    dest.x = (ui->window_width - dest.w) / 2;
    dest.y = (ui->window_height - dest.h) / 2;

    // render 
    ui_clear(ui);
    SDL_RenderCopy(ui->renderer, texture, NULL, &dest);
    ui_present(ui);

    // free texture
    SDL_DestroyTexture(texture);
}

//handle keyboard event
EventType ui_handle_events(void) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            return EVENT_QUIT;
        }

        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_LEFT:
                    return EVENT_ROTATE_LEFT;

                case SDLK_RIGHT:
                    return EVENT_ROTATE_RIGHT;

                case SDLK_UP:
                    return EVENT_ROTATE_SMALL_LEFT;

                case SDLK_DOWN:
                    return EVENT_ROTATE_SMALL_RIGHT;

                case SDLK_r:
                    return EVENT_RESET;

                case SDLK_s:
                    return EVENT_SAVE;

                case SDLK_RETURN:
                case SDLK_KP_ENTER:
                    return EVENT_PROCESS;

                case SDLK_q:
                case SDLK_ESCAPE:
                    return EVENT_QUIT;
            }
        }
    }

    return EVENT_NONE;
}

// keys manual in terminal 
void ui_display_text(UI *ui, const char *text, int x, int y) {
    // in terminal for now, will be in window later
    (void)ui;
    (void)x;
    (void)y;
    //handle unused parameter for flags -Werror
    printf("%s\n", text);
}
