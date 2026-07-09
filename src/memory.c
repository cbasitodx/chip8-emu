#include "memory.h"

int load_rom_in_memory(const char* rom_path) {
    FILE* stream = fopen(rom_path, "rb");
    if(stream == NULL) {
        return FAILURE;
    }

    // Load the ROM in memory
    fread(
        (memory + pc),   // We start loading the ROM at the beginning of the PC,
        sizeof(byte_t),  // and what we'll be loading is of the size of a byte.
        MEM_SIZE_B - pc, // We'll be loading MEM_SIZE_B - pc of those bytes.
        stream           // This is the target buffer
    );
    
    // Fail if EOF was not reached: either an I/O error occurred, or the ROM
    // is larger than the available memory buffer and was silently truncated
    if(feof(stream) == 0) {
        fclose(stream);
        return FAILURE;
    }

    fclose(stream);
    return SUCCESS;
}