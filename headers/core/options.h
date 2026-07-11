#ifndef OPTIONS_H
#define OPTIONS_H

#include <stdbool.h>

typedef struct {
    int cpu_ips;
    int timers_freq_hz;
} Chip8TimingBehaviour;

typedef struct {
    bool instr_b_og_behaviour;
    bool instr_8_left_shift_og_behaviour;
    bool instr_8_right_shift_og_behaviour;
    bool instr_f_store_og_behaviour;
    bool instr_f_load_og_behaviour;
} Chip8InstructionBehaviour;

typedef struct {
    Chip8TimingBehaviour timing;
    Chip8InstructionBehaviour instructions;
} Chip8Options;

Chip8Options chip8_default_options(void);
Chip8Options chip8_normalize_options(Chip8Options options);

#endif
