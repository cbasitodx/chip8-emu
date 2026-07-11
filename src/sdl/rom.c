#include "sdl/rom.h"

#include <stdio.h>
#include <stdlib.h>

bool sdl_read_rom_file(const char *rom_path, byte_t **out_rom, size_t *out_rom_size) {
    FILE* stream = fopen(rom_path, "rb");
    if(stream == NULL) {
        return false;
    }

    if(fseek(stream, 0, SEEK_END) != 0) {
        fclose(stream);
        return false;
    }
    
    long file_size = ftell(stream);
    // We'll be loading MEM_SIZE_B - pc of those bytes.
    if(file_size < 0 || (size_t)file_size > MEM_SIZE_B - CHIP8_PROGRAM_START) {
        fclose(stream);
        return false;
    }
    
    if(fseek(stream, 0, SEEK_SET) != 0) {
        fclose(stream);
        return false;
    }
    
    byte_t *rom = malloc((size_t)file_size);
    if(rom == NULL) {
        fclose(stream);
        return false;
    }
    
    // We start loading the ROM at the beginning of the PC,
    // Load the ROM in memory
    size_t bytes_read = fread(
        rom,
        sizeof(byte_t),  // and what we'll be loading is of the size of a byte.
        (size_t)file_size,
        stream           // This is the target buffer
    );

    // Fail if EOF was not reached: either an I/O error occurred, or the ROM
    // is larger than the available memory buffer and was silently truncated
    if(bytes_read != (size_t)file_size) {
        free(rom);
        fclose(stream);
        return false;
    }

    fclose(stream);
    *out_rom = rom;
    *out_rom_size = (size_t)file_size;
    return true;
}

void sdl_free_rom(byte_t *rom) {
    free(rom);
}
