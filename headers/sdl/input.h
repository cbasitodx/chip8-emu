#ifndef SDL_INPUT_H
#define SDL_INPUT_H

#include <SDL3/SDL.h>

#include "core/chip8.h"

void sdl_input_handle_event(const SDL_Event *event, Chip8 *chip8);

#endif
