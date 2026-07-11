#ifndef RUNTIME_H
#define RUNTIME_H

#include <stdbool.h>

#include "core/chip8.h"
#include "core/options.h"

typedef struct {
    long cpu_elapsed_ns;
    long timers_elapsed_ns;
    long display_elapsed_ns;
    long cpu_period_ns;
    long timers_period_ns;
    Chip8InstructionBehaviour instruction_behaviour;
} Chip8Runtime;

typedef struct {
    bool frame_due;
    bool sound_active_during_update;
} Chip8RuntimeUpdate;

void chip8_runtime_init(Chip8Runtime *runtime, Chip8Options options);
Chip8RuntimeUpdate chip8_runtime_update(Chip8Runtime *runtime, Chip8 *chip8, long elapsed_ns);
long chip8_runtime_ns_until_next_update(const Chip8Runtime *runtime);

#endif
