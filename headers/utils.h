#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#include "architecture.h"

void _print_mem_debug(const byte_t* memory);

void _print_display_debug(const byte_t disp[DISPLAY_HEIGHT][BYTES_PER_ROW]);

bool is_valid_file_path(const char* path);

#endif
