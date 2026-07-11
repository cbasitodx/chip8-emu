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

// #include <stdint.h>
// #include <stdbool.h>
// #include <unistd.h>
// #include <stdio.h>
// #include <string.h>
// #include <stdlib.h>
// #include <time.h>

#include <SDL3/SDL.h>
#include <stdio.h>

#include "core/chip8.h"
#include "core/runtime.h"
#include "core/timing.h"
#include "sdl/display.h"
#include "sdl/input.h"
#include "sdl/rom.h"
#include "sdl/sound.h"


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
    
    // Try to load the ROM in memory
    const char *rom_path = argv[1];
    byte_t *rom = NULL;
    size_t rom_size = 0;
    if(!sdl_read_rom_file(rom_path, &rom, &rom_size)) {
        printf("[CHIP-8 EMU]: Invalid ROM file path.\n");
        return FAILURE;
    }

    Chip8 chip8;
    chip8_init(&chip8);
    if(!chip8_load_rom(&chip8, rom, rom_size)) {
        sdl_free_rom(rom);
        return FAILURE;
    }
    sdl_free_rom(rom);

    // Try to initialize the display
    if(!sdl_display_init()) {
        return FAILURE;
    }

    // Try to initialize sound output
    if(!sdl_sound_init()) {
        sdl_display_shutdown();
        return FAILURE;
    }

    // This loop should perform the fetch-decode-execute cycle at CPU_IPS instructions per second 
    // (less than the host CPU where this emulator is running),
    // the clocks should be updated at a rate of 60Hz (decreased in 1 60 times per second),
    // and the display should be rendered at 60Hz
    // To do that, we start by fetching the current time
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC,&now);
    struct timespec previous_update = now;
    Chip8Runtime runtime;
    chip8_runtime_init(&runtime);

    int result = SUCCESS;
    while(true) {
        // Handle any possible keystrokes
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type == SDL_EVENT_QUIT) {
                sdl_sound_shutdown();
                sdl_display_shutdown();
                return result;
            }

            sdl_input_handle_event(&event, &chip8);
        }

        // Calculate how many nanoseconds has passed since the last runtime update
        clock_gettime(CLOCK_MONOTONIC,&now);
        long elapsed_ns = (now.tv_sec - previous_update.tv_sec) * NS_PER_SECOND + (now.tv_nsec - previous_update.tv_nsec);
        previous_update = now;
        Chip8RuntimeUpdate runtime_update = chip8_runtime_update(&runtime, &chip8, elapsed_ns);

        sdl_sound_set_enabled(runtime_update.sound_active_during_update);

        // If we are due to update the screen and it has actually changed (it's dirty)...
        if(runtime_update.frame_due && chip8_display_dirty(&chip8)) {
            // Rendering takes time, so we are in risk of falling behind
            if(!sdl_display_render(chip8_display(&chip8))) {
                result = FAILURE;
                break;
            }

            // Mark the display as not dirty
            chip8_clear_display_dirty(&chip8);
        }

        // Calculate when is the next update due and sleep until then
        long sleep_ns = chip8_runtime_ns_until_next_update(&runtime);

        // Don't sleep if we are already due
        if(sleep_ns <= 0) {
            continue;
        }

        // If we are not due, sleep 
        struct timespec sleep_time = {
            .tv_sec = sleep_ns / NS_PER_SECOND,
            .tv_nsec = sleep_ns % NS_PER_SECOND
        };

        if(sleep_time.tv_sec > 0 || sleep_time.tv_nsec > 0) {
            nanosleep(&sleep_time, NULL);
        }
    }

    // Cleanup
    sdl_sound_shutdown();
    sdl_display_shutdown();
    return result;
}
