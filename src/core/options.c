#include "core/options.h"

Chip8Options chip8_default_options(void) {
    return (Chip8Options){
        .timing = {
            .cpu_ips = 700,
            .timers_freq_hz = 60
        },
        .instructions = {
            .instr_b_og_behaviour = true,
            .instr_8_left_shift_og_behaviour = false,
            .instr_8_right_shift_og_behaviour = false,
            .instr_f_store_og_behaviour = true,
            .instr_f_load_og_behaviour = true
        }
    };
}

Chip8Options chip8_normalize_options(Chip8Options options) {
    Chip8Options default_options = chip8_default_options();

    if(options.timing.cpu_ips <= 0) {
        options.timing.cpu_ips = default_options.timing.cpu_ips;
    }

    if(options.timing.timers_freq_hz <= 0) {
        options.timing.timers_freq_hz = default_options.timing.timers_freq_hz;
    }

    return options;
}
