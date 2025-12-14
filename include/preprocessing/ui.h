
#ifndef UI_H
#define UI_H

#include <SDL2/SDL.h>

// user struct
typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    int window_width;
    int window_height;
} UI;

// event type
typedef enum {
    EVENT_QUIT,
    EVENT_ROTATE_LEFT,        // Rotation -5°
    EVENT_ROTATE_RIGHT,       // Rotation +5°
    EVENT_ROTATE_SMALL_LEFT,  // Rotation -1°
    EVENT_ROTATE_SMALL_RIGHT, // Rotation +1°
    EVENT_RESET,              // Reset angle 0°
    EVENT_SAVE,               // Save image
    EVENT_PROCESS,            // Start preprocessing
    EVENT_NONE                // nothing
} EventType;

// Initialize and destroy
UI* ui_init(int width, int height, const char *title);
void ui_destroy(UI *ui);

// show
void ui_clear(UI *ui);
void ui_present(UI *ui);
void ui_display_surface(UI *ui, SDL_Surface *surface);

// event
EventType ui_handle_events(void);

// text print
void ui_display_text(UI *ui, const char *text, int x, int y);

#endif // UI_H
