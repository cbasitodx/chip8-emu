#include "display.h"

#include <SDL3/SDL.h>
#include <stdio.h>

#define DISPLAY_SCALE 10
#define WINDOW_WIDTH (DISPLAY_WIDTH * DISPLAY_SCALE)
#define WINDOW_HEIGHT (DISPLAY_HEIGHT * DISPLAY_SCALE)

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_FRect lit_pixels[DISPLAY_WIDTH * DISPLAY_HEIGHT];

static void display_log_error(const char *message) {
    fprintf(stderr, "[CHIP-8 EMU]: %s: %s\n", message, SDL_GetError());
}

bool display_init(void) {
    if(!SDL_Init(SDL_INIT_VIDEO)) {
        display_log_error("Could not initialize SDL video");
        return false;
    }

    if(!SDL_CreateWindowAndRenderer(
        "CHIP-8 Emulator",
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_RESIZABLE,
        &window,
        &renderer
    )) {
        display_log_error("Could not create SDL window and renderer");
        display_shutdown();
        return false;
    }

    if(!SDL_SetRenderLogicalPresentation(
        renderer,
        DISPLAY_WIDTH,
        DISPLAY_HEIGHT,
        SDL_LOGICAL_PRESENTATION_INTEGER_SCALE
    )) {
        display_log_error("Could not set SDL logical presentation");
        display_shutdown();
        return false;
    }

    SDL_SetRenderVSync(renderer, SDL_RENDERER_VSYNC_DISABLED);
    return true;
}

void display_shutdown(void) {
    if(renderer != NULL) {
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
    }

    if(window != NULL) {
        SDL_DestroyWindow(window);
        window = NULL;
    }

    SDL_Quit();
}

bool display_process_events(void) {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
        if(event.type == SDL_EVENT_QUIT) {
            return false;
        }
    }

    return true;
}

bool display_render(const byte_t disp[DISPLAY_HEIGHT][BYTES_PER_ROW]) {
    if(!SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE)) {
        display_log_error("Could not set SDL clear color");
        return false;
    }

    if(!SDL_RenderClear(renderer)) {
        display_log_error("Could not clear SDL renderer");
        return false;
    }

    int lit_pixel_count = 0;
    for(int row = 0; row < DISPLAY_HEIGHT; row++) {
        for(int col = 0; col < DISPLAY_WIDTH; col++) {
            byte_t mask = 0x80 >> (col % 8);
            if((disp[row][col / 8] & mask) == 0) {
                continue;
            }

            lit_pixels[lit_pixel_count++] = (SDL_FRect){
                .x = (float)col,
                .y = (float)row,
                .w = 1.0f,
                .h = 1.0f
            };
        }
    }

    if(lit_pixel_count > 0) {
        if(!SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE)) {
            display_log_error("Could not set SDL pixel color");
            return false;
        }

        if(!SDL_RenderFillRects(renderer, lit_pixels, lit_pixel_count)) {
            display_log_error("Could not draw SDL pixels");
            return false;
        }
    }

    if(!SDL_RenderPresent(renderer)) {
        display_log_error("Could not present SDL renderer");
        return false;
    }

    return true;
}
