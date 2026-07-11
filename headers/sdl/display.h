#ifndef SDL_DISPLAY_H
#define SDL_DISPLAY_H

#include <stdbool.h>

#include "core/chip8.h"

bool sdl_display_init(void);
void sdl_display_shutdown(void);
bool sdl_display_render(const byte_t disp[DISPLAY_HEIGHT][BYTES_PER_ROW]);

#endif
