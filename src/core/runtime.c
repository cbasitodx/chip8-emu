#include "core/runtime.h"

#include <string.h>

#include "core/cpu.h"
#include "core/timing.h"

static long period_from_frequency_hz(int frequency_hz) {
    return NS_PER_SECOND / frequency_hz;
}

void chip8_runtime_init(Chip8Runtime *runtime, Chip8Options options) {
    options = chip8_normalize_options(options);

    memset(runtime, 0, sizeof(*runtime));
    runtime->cpu_period_ns = period_from_frequency_hz(options.timing.cpu_ips);
    runtime->timers_period_ns = period_from_frequency_hz(options.timing.timers_freq_hz);
    runtime->instruction_behaviour = options.instructions;
}

Chip8RuntimeUpdate chip8_runtime_update(Chip8Runtime *runtime, Chip8 *chip8, long elapsed_ns) {
    Chip8RuntimeUpdate update = {0};

    runtime->cpu_elapsed_ns += elapsed_ns;
    runtime->timers_elapsed_ns += elapsed_ns;
    runtime->display_elapsed_ns += elapsed_ns;

    // Check if we are due for a fetch-decode-execute
    // We use a while so we can execute all overdue instructions in case of falling behind the 
    // intended execution speed
    while(runtime->cpu_elapsed_ns >= runtime->cpu_period_ns) {
        cpu_step(chip8, &runtime->instruction_behaviour);

        // Advance to the next cpu fetch-decode-execute cycle
        runtime->cpu_elapsed_ns -= runtime->cpu_period_ns;
    }

    // (edge case)
    // A sound_timer value of (for example) 1 can be set by an instruction and then consumed by
    // a due timer tick in the same update, so report whether sound was active at
    // any point during this runtime update.
    update.sound_active_during_update = chip8_sound_enabled(chip8);

    // Check if we are due for a timer update.
    // We use a while so we can execute all overdue instructions in case of falling behind the 
    // intended execution speed
    while(runtime->timers_elapsed_ns >= runtime->timers_period_ns) {
        chip8_tick_timers(chip8);

        // Advance to the next timers update
        runtime->timers_elapsed_ns -= runtime->timers_period_ns;
    }

    // (edge case, continuation)
    // If the sound timer was active before being 0 in the previous update,
    // we have to register that in order to make the beep somewhere in the frontend. 
    // After that, it can safely stop beeping
    update.sound_active_during_update = update.sound_active_during_update || chip8_sound_enabled(chip8);

    // Render at 60Hz. If rendering falls behind, draw one current frame and
    // skip missed video frames so CPU and timer catch-up stay in charge.
    if(runtime->display_elapsed_ns >= runtime->timers_period_ns) {
        update.frame_due = true;

        // Intermediate frames skipping.
        // If we fall behind, just advance and don't render those frames we missed
        // (they are not crucial, unlike instructions and timers)
        do {
            runtime->display_elapsed_ns -= runtime->timers_period_ns;
        } while(runtime->display_elapsed_ns >= runtime->timers_period_ns);
    }

    return update;
}

long chip8_runtime_ns_until_next_update(const Chip8Runtime *runtime) {
    long next_cpu_update = runtime->cpu_period_ns - runtime->cpu_elapsed_ns;
    long next_timers_update = runtime->timers_period_ns - runtime->timers_elapsed_ns;
    long next_display_update = runtime->timers_period_ns - runtime->display_elapsed_ns;

    long next_update = next_cpu_update;
    if(next_timers_update < next_update) {
        next_update = next_timers_update;
    }
    if(next_display_update < next_update) {
        next_update = next_display_update;
    }

    return next_update;
}
