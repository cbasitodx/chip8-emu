// TODO: ADD AND CHECK COMMENTS
// TODO: READ KEYBOARD SOMEHOW
// TODO: ADD ARGUMENT PARSING FOR OLD AND NEW FEATURES OF THE CHIP 8 (FLAGS)
// TODO: ADD ERRORS FOR DEBUGGING
// TODO: ADD OPTIONAL SCREEN DISPLAY (SO SDL3 IS NOT USED)
/*
TAKE A LOOK AT THIS:

Shouldn't instr_get_ket be subject to a very fast keyboard stroke that does not gets       
registered because we are looping?                                                            

--

You're right to flag it, but the concern is actually the reverse of what you'd expect. With pc
-= 2, the instruction keeps re-executing every cycle until a key is detected — so a fast
stroke won't be missed, you're actively polling. The real problem is the opposite:

The current code fires the moment a key is pressed down. The COSMAC VIP spec says it should
only register on release (press + release). That means:

- With the current code, if VX holds key 5 and there's another FX0A right after, it may
immediately trigger again because key 5 is still physically held.
- To fix it properly, you need a two-phase state machine: wait until a key goes from up →
down, then wait until it goes from down → up, then register it and advance.

That requires tracking the previous keypad state (a keypad_prev[16] array), which the current
architecture doesn't have yet.
*/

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

#include "architecture.h"
#include "instructions.h"
#include "cpu.h"
#include "memory.h"
#include "display.h"
#include "utils.h"
#include "timing.h"
#include "sound.h"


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
    
    // Memory initialization
    // Load the font in memory in the range 0x50-0x9F by popular convention
    for (size_t i = 0; i < sizeof(fontset); i++) {
        memory[0x50 + i] = fontset[i];
    }

    // Try to load the ROM in memory
    const char *rom_path = argv[1];
    if(!is_valid_file_path(rom_path)) {
        printf("[CHIP-8 EMU]: Invalid ROM file path.\n");
        return FAILURE;
    }
    if(load_rom_in_memory(rom_path) == FAILURE) {
        return FAILURE;
    }

    // Try to initialize the display
    if(!display_init()) {
        return FAILURE;
    }

    // Try to initialize sound output
    if(!sound_init()) {
        display_shutdown();
        return FAILURE;
    }

    // Fetch/decode/execute loop
    // This loop should run at CPU_IPS instructions per second (less than the host CPU where this emulator is running),
    // the clocks should be updated at a rate of 60Hz (decreased in 1 60 times per second),
    // and the display should be rendered at 60Hz
    // To do that, we start by fetching the current time
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC,&now);

    // The next fetch-decode-execute cycle should be after cpu_period_ns.
    // Initialize it safely
    struct timespec next_fetch_decode_exec_update = now;
    timespec_add_ns(&next_fetch_decode_exec_update, cpu_period_ns);

    // The next timer update should be after system_period_ns
    // Initialize it safely
    struct timespec next_timers_update = now;
    timespec_add_ns(&next_timers_update, timers_period_ns);

    // The next display render should be after system_period_ns
    // Initialize it safely
    struct timespec next_display_update = now;
    timespec_add_ns(&next_display_update, timers_period_ns);

    instruction_t instruction_to_be_executed_raw;
    int result = SUCCESS;
    while(true) {
        if(!display_process_events()) {
            break;
        }

        // Check if we are due for a fetch-decode-execute
        // We use a while so we can execute all overdue instructions in case of falling behind the 
        // intended execution speed
        clock_gettime(CLOCK_MONOTONIC,&now);
        while(timespec_due(now, next_fetch_decode_exec_update)) {
            // Fetch the instruction to be executed and update the PC
            // Create an Instruction struct for the decode and execute phase
            fetch(&instruction_to_be_executed_raw);
            Instruction instruction_to_be_executed = (Instruction){0};
            instruction_to_be_executed.instruction_raw = &instruction_to_be_executed_raw;

            // Decode & Execute (grouped for simplicity)
            decode_and_execute(&instruction_to_be_executed);

            // Advance to the next cpu fetch-decode-execute cycle
            timespec_add_ns(&next_fetch_decode_exec_update, cpu_period_ns);
        }

        // Apply any sound timer change before a due timer tick can reduce it 
        // (and potentially make it 0)
        sound_set_enabled(sound_timer > 0);

        // Check if we are due for a timer update.
        // We use a while so we can execute all overdue instructions in case of falling behind the 
        // intended execution speed
        clock_gettime(CLOCK_MONOTONIC,&now);
        while(timespec_due(now, next_timers_update)) {
            // Update timers
            if(delay_timer > 0) delay_timer -= 1;
            if(sound_timer > 0) sound_timer -= 1;

            // Advance to the next timers update
            timespec_add_ns(&next_timers_update, timers_period_ns);
        }

        sound_set_enabled(sound_timer > 0);

        // Render at 60Hz. If rendering falls behind, draw one current frame and
        // skip missed video frames so CPU and timer catch-up stay in charge.
        clock_gettime(CLOCK_MONOTONIC,&now);
        if(timespec_due(now, next_display_update)) {
            // Rendering takes time, so we are in risk of falling behind
            if(!display_render(display)) {
                result = FAILURE;
                break;
            }

            // Intermediate frames skipping.
            // If we fall behind, just advance and don't render those frames we missed
            // (they are not crucial, unlike instructions and timers)
            clock_gettime(CLOCK_MONOTONIC,&now);
            do {
                timespec_add_ns(&next_display_update, timers_period_ns);
            } while(timespec_due(now, next_display_update));
        }

        // Calculate when is the next update due and sleep until then
        clock_gettime(CLOCK_MONOTONIC, &now);
        struct timespec next_update = timespec_min(
            next_fetch_decode_exec_update,
            timespec_min(next_timers_update, next_display_update)
        );

        // Don't sleep if we are already due
        if(timespec_due(now, next_update)) {
            continue;
        }

        // If we are not due, sleep 
        struct timespec sleep_time = {
            .tv_sec = next_update.tv_sec - now.tv_sec,
            .tv_nsec = next_update.tv_nsec - now.tv_nsec
        };

        if(sleep_time.tv_nsec < 0) {
            sleep_time.tv_sec -= 1;
            sleep_time.tv_nsec += NS_PER_SECOND;
        }

        if(sleep_time.tv_sec > 0 || sleep_time.tv_nsec > 0) {
            nanosleep(&sleep_time, NULL);
        }
    }

    sound_shutdown();
    display_shutdown();
    return result;
}
