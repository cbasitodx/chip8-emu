#ifndef CPU_H
#define CPU_H

#include "instructions.h"

void fetch(instruction_t* out_instruction);

void decode_and_execute(Instruction* instruction);

#endif
