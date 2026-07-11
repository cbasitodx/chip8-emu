#ifndef SDL_ROM_H
#define SDL_ROM_H

#include <stdbool.h>
#include <stddef.h>

#include "core/chip8.h"

bool sdl_read_rom_file(const char *rom_path, byte_t **out_rom, size_t *out_rom_size);
void sdl_free_rom(byte_t *rom);

#endif
