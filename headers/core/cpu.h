#ifndef CPU_H
#define CPU_H

#include "core/instructions.h"
#include "core/options.h"

instruction_t fetch(Chip8 *chip8);
void cpu_step(Chip8 *chip8, const Chip8InstructionBehaviour *instruction_behaviour);
void decode_and_execute(Chip8 *chip8, Instruction *instruction, const Chip8InstructionBehaviour *instruction_behaviour);

#endif
