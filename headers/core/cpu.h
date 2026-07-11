#ifndef CPU_H
#define CPU_H

#include "core/instructions.h"

instruction_t fetch(Chip8 *chip8);
void decode_and_execute(Chip8 *chip8, Instruction *instruction);

#endif
