#include "utils.h"

void _print_mem_debug(const byte_t* memory) {
    for(int i = 0; i < MEM_SIZE_B; i++) {
        printf("%02X ", memory[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }

    return;
}

void _print_display_debug(const byte_t disp[DISPLAY_HEIGHT][BYTES_PER_ROW]) {
    for(int row = 0; row < DISPLAY_HEIGHT; row++) {
        for(int col = 0; col < BYTES_PER_ROW; col++) {
            byte_t b = disp[row][col];
            for(int bit = 7; bit >= 0; bit--) {
                printf("%c", (b >> bit) & 1 ? '#' : '.');
            }
        }
        printf("\n");
    }
}

bool is_valid_file_path(const char* path) {
    return access(path, F_OK) == SUCCESS;
}