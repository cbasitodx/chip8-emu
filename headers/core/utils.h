#ifndef UTILS_H
#define UTILS_H

#include "core/chip8.h"

void _print_mem_debug(const byte_t *memory);
void _print_display_debug(const byte_t disp[DISPLAY_HEIGHT][BYTES_PER_ROW]);

#endif
