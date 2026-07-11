#include "core/cpu.h"

#include <string.h>

static void cpu_save_keypad_state(Chip8 *chip8) {
    memcpy(chip8->keypad_prev, chip8->keypad, sizeof(chip8->keypad));
}

instruction_t fetch(Chip8 *chip8) {
    // Read the instruction that the PC is pointing at
    // (every instruction is 2 bytes = 16 bits)
    // Merges the two bytes into one using a logic OR
    // The bitshift is performed to move the 8 bits of the first byte to the 
    // beginning of the 16 bits (2 bytes) instruction
    instruction_t instruction = (chip8->memory[chip8->pc] << 8) | chip8->memory[chip8->pc + 1];

    // Increment the PC (advance to the next 2 bytes)
    chip8->pc += 2;
    return instruction;
}

void cpu_step(Chip8 *chip8, const Chip8InstructionBehaviour *instruction_behaviour) {
    // Fetch the instruction to be executed and update the PC
    instruction_t instruction_to_be_executed_raw = fetch(chip8);

    // Create an Instruction struct for the decode and execute phase
    Instruction instruction_to_be_executed = (Instruction){0};
    instruction_to_be_executed.instruction_raw = instruction_to_be_executed_raw;

    // Decode & Execute (grouped for simplicity)
    decode_and_execute(chip8, &instruction_to_be_executed, instruction_behaviour);
    cpu_save_keypad_state(chip8);
}

void decode_and_execute(Chip8 *chip8, Instruction* instruction, const Chip8InstructionBehaviour *instruction_behaviour) {
    // Break the 2 bytes of the (raw) instruction into 4 nibbles
    // A nibble is half a byte, so 4 bits each
    instruction_t raw = instruction->instruction_raw;

    // We need to perform shifts to set the nibble we are interested in at the
    // first four bits. Otherwise, C will silently truncate (and the mask
    // is not going to work either)
    nibble_t op_code = (raw >> 12) & 0xF; // First 4 bits
    nibble_t nibble_2 = (raw >> 8)  & 0xF;
    nibble_t nibble_3 = (raw >> 4)  & 0xF;
    nibble_t nibble_4 =  raw        & 0xF; // Last 4 bits

    // Fill the rest of the instruction struct and execute the
    // corresponding behavious
    switch (op_code)
    {
    case 0x0:
        // To do a correct concatenation, we need to put each nibble in the 
        // adequate position of the word (12 bits)
        switch ((nibble_2 << 8) | (nibble_3 << 4) | nibble_4)
        {
        case 0x0E0:
            // Clear display
            instr_clear_display(chip8);
            break;

        case 0x0EE:
            // Return
            instr_return(chip8);
            break;

        default:
            // Execute machine language routine
            // (deprecated)
            // TODO: Error raising
            break;
        }
        break;
    case 0x1:
        // Only one instruction with OP Code 0x1: Jump
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        instr_jump(chip8, instruction);
        break;
    case 0x2:
        // Only one instruction with OP Code 0x2: Call subroutine
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        instr_call_subroutine(chip8, instruction);
        break;
    case 0x3:
        // Only one instruction with OP Code 0x3: Skip conditionally (x eq)
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_jump_cond_x_eq(chip8, instruction);
        break;
    case 0x4:
        // Only one instruction with OP Code 0x4: Skip conditionally (x neq)
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_jump_cond_x_neq(chip8, instruction);
        break;
    case 0x5:
        // Only one instruction with OP Code 0x5: Skip conditionally (x & y eq)
        instruction->x_register = nibble_2;
        instruction->y_register = nibble_3;
        instr_jump_cond_x_y_eq(chip8, instruction);
        break;
    case 0x6:
        // Only one instruction with OP Code 0x6: Set
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_set_register_x(chip8, instruction);
        break;
    case 0x7:
        // Only one instruction with OP Code 0x7: Add
        // NOTE: This instruction does not affects the flag registry VF in case of an overflow
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_add_val_register_x(chip8, instruction);
        break;
    case 0x8:
        // This is needed by all of the 0x8... instructions
        instruction->x_register = nibble_2;
        instruction->y_register = nibble_3;
        switch (nibble_4)
        {
        case 0x0:
            instr_set_register_x_to_register_y(chip8, instruction);
            break;
        
        case 0x1:
            instr_or_register_x_register_y(chip8, instruction);
            break;
        
        case 0x2:
            instr_and_register_x_register_y(chip8, instruction);
            break;    
        
        case 0x3:
            instr_xor_register_x_register_y(chip8, instruction);
            break;
        
        case 0x4:
            instr_add_register_x_register_y(chip8, instruction);
            break;
        
        case 0x5:
            instr_sub_register_x_register_y_x_min_y(chip8, instruction);
            break;
        
        case 0x6:
            if(instruction_behaviour->instr_8_right_shift_og_behaviour) {
                instr_right_shift_register_x_with_register_y_og(chip8, instruction);
            } else {
                instr_right_shift_register_x_with_register_y_new(chip8, instruction);
            }
            break;
        
        case 0x7:
            instr_sub_register_x_register_y_y_min_x(chip8, instruction);
            break;
        
        case 0xE:
            if(instruction_behaviour->instr_8_left_shift_og_behaviour) {
                instr_left_shift_register_x_with_register_y_og(chip8, instruction);
            } else {
                instr_left_shift_register_x_with_register_y_new(chip8, instruction);
            }
            break;

        default:
            // TODO (Edge case)
            break;
        }
        break;
    case 0x9:
        // Only one instruction with OP Code 0x9: Skip conditionally (x & y neq)
        instruction->x_register = nibble_2;
        instruction->y_register = nibble_3;
        instr_jump_cond_x_y_neq(chip8, instruction);
        break;
    case 0xA:
        // Only one instruction with OP Code 0xA: Set Index
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        instr_set_idx_register(chip8, instruction);
        break;
    case 0xB:
        // Only one instruction with OP Code 0xB: Jump with offset
        // This instruction can behave in two ways: Either BNNN or BXNN
        // This is controlled by the flag B_INSTR_BEHAVIOUR
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        if(instruction_behaviour->instr_b_og_behaviour) {
            instr_jump_with_offset_og(chip8, instruction);
        } 
        else {
            instruction->x_register = nibble_2;
            instr_jump_with_offset_new(chip8, instruction);
        }
        break;
    case 0xC:
        // Only one instruction with OP Code 0xC: Random
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_rand_register_x(chip8, instruction);
        break;
    case 0xD:
        // Only one instruction with OP Code 0xD: Display
        // NOTE: This intruction does affects the flag registry VF
        instruction->x_register = nibble_2;
        instruction->y_register = nibble_3;
        instruction->n_4bnumber = nibble_4;
        instr_display(chip8, instruction);
        break;
    case 0xE:
        // This is needed by all of the 0xE... instructions
        instruction->x_register = nibble_2;
        switch ((nibble_3 << 4) | nibble_4)
        {
        case 0x9E:
            instr_skip_if_key_in_register_x_pressed(chip8, instruction);
            break;
        
        case 0xA1:
            instr_skip_if_key_in_register_x_not_pressed(chip8, instruction);
            break;

        default:
            // TODO (Edge case)
            break;
        }
        break;
    case 0xF:
        // This is needed by all of the 0xF... instructions
        instruction->x_register = nibble_2;
        switch ((nibble_3 << 4) | nibble_4)
        {
        case 0x07:
            instr_set_register_x_to_delay_timer(chip8, instruction);
            break;
        
        case 0x15:
            instr_set_delay_timer_to_register_x(chip8, instruction);
            break;
        
        case 0x18:
            instr_set_sound_timer_to_register_x(chip8, instruction);
            break;
        
        // Note: no instruction to read sound timer.
        // It beeps as long as it's above 0

        case 0x1E:
            instr_add_register_x_to_index(chip8, instruction);
            break;
        
        case 0x0A:
            instr_get_key(chip8, instruction);
            break;

        case 0x29:
            instr_font_char(chip8, instruction);
            break;

        case 0x33:
            instr_binary_to_decimal(chip8, instruction);
            break;

        case 0x55:
            if(instruction_behaviour->instr_f_store_og_behaviour) {
                instr_store_in_mem_og(chip8, instruction);
            } else {
                instr_store_in_mem_new(chip8, instruction);
            }
            break;

        case 0x65:
            if(instruction_behaviour->instr_f_load_og_behaviour) {
                instr_load_from_mem_og(chip8, instruction);
            } else {
                instr_load_from_mem_new(chip8, instruction);
            }
            break;

        default:
            // TODO (Edge case)
            break;
        }
        break;

    default:
        // TODO (Edge case)
        break;
    }
}
