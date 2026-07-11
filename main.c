// TODO: ADD AND CHECK COMMENTS
// TODO: ADD ARGUMENT PARSING FOR OLD AND NEW FEATURES OF THE CHIP 8 (FLAGS)
// TODO: ADD ERRORS FOR DEBUGGING
// TODO: ADD OPTIONAL SCREEN DISPLAY (SO SDL3 IS NOT USED)

// TODO (OPTIONAL): ADD DEBUG CAPABILITIES


// ** SPECS FETCHED FROM: https://tobiasvl.github.io/blog/write-a-chip-8-emulator/#stack ** //
/*
EXTRA INFO:
    - Endianness: Big Endian (most significant byte is stored at the lowest memory position. This is the "natural" order when reading)
*/

#include <stdio.h>

#include "core/chip8.h"
#include "sdl/frontend.h"

int main(int argc, char *argv[]) {
    if(argc < 2) {
        printf("[CHIP-8 EMU]: Expected a ROM file path.\n");
        return FAILURE;
    }
    else if(argc > 2) {
        printf("[CHIP-8 EMU]: Too many arguments.\n");
        return FAILURE;
    }
    
    // argc == 2
    
    const char *rom_path = argv[1];
    Chip8Options options = chip8_default_options();
    return sdl_frontend_run(rom_path, options);
}
