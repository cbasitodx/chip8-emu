#include <stdlib.h>
#include <string.h>

#include "instructions.h"

void instr_clear_display() {
    memset(display, 0, sizeof display);
}

void instr_return() {
    mem_addr_t stack_head = stack.pop(&stack);
    pc = stack_head;
}

void instr_jump(Instruction* instruction) {
    pc = instruction->nnn_12baddress;
}

void instr_call_subroutine(Instruction* instruction) {
    stack.push(&stack, pc);
    pc = instruction->nnn_12baddress;
}

void instr_jump_cond_x_eq(Instruction* instruction) {
    // Fetch VX
    byte_t vx = v[instruction->x_register];

    // Update PC conditionally
    if(vx == instruction->nn_8bnumber) { pc += 2; }
}

void instr_jump_cond_x_neq(Instruction* instruction) {
    // Fetch VX
    byte_t vx = v[instruction->x_register];

    // Update PC conditionally
    if(vx != instruction->nn_8bnumber) { pc += 2; }
}

void instr_jump_cond_x_y_eq(Instruction* instruction) {
    // Fetch VX and VY
    byte_t vx = v[instruction->x_register];
    byte_t vy = v[instruction->y_register];

    // Update PC conditionally
    if(vx == vy) { pc += 2; }
}

void instr_set_register_x(Instruction* instruction) {
    v[instruction->x_register] = instruction->nn_8bnumber;
}

void instr_add_val_register_x(Instruction* instruction) {
    v[instruction->x_register] += instruction->nn_8bnumber;
}

void instr_set_register_x_to_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->y_register];
}

void instr_or_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] | v[instruction->y_register];
}

void instr_and_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] & v[instruction->y_register];
}

void instr_xor_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] ^ v[instruction->y_register];
}

void instr_add_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] + v[instruction->y_register];
    
    // Overflow checking
    if(v[instruction->x_register] + v[instruction->y_register] > 255) { v[0xF] = 1; }
    else { v[0xF] = 0; }
}

void instr_sub_register_x_register_y_x_min_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] - v[instruction->y_register];
    
    // Underflow checking
    if(v[instruction->x_register] >= v[instruction->y_register]) { v[0xF] = 1; }
    else { v[0xF] = 0; }
}

void instr_right_shift_register_x_with_register_y_og(Instruction* instruction) {
    // Put the value of VY into VX
    v[instruction->x_register] = v[instruction->y_register];
    
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the right
    v[instruction->x_register] = v[instruction->x_register] >> 1;   
}

void instr_right_shift_register_x_with_register_y_new(Instruction* instruction) {
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the right
    v[instruction->x_register] = v[instruction->x_register] >> 1;    
}

void instr_sub_register_x_register_y_y_min_x(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->y_register] - v[instruction->x_register];
    
    // Underflow checking
    if(v[instruction->y_register] >= v[instruction->x_register]) { v[0xF] = 1; }
    else { v[0xF] = 0; }
}

void instr_left_shift_register_x_with_register_y_og(Instruction* instruction) {
    // Put the value of VY into VX
    v[instruction->x_register] = v[instruction->y_register];
    
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the left
    v[instruction->x_register] = v[instruction->x_register] << 1;    
}

void instr_left_shift_register_x_with_register_y_new(Instruction* instruction) {
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the left
    v[instruction->x_register] = v[instruction->x_register] << 1;    
}

void instr_jump_cond_x_y_neq(Instruction* instruction) {
    // Fetch VX and VY
    byte_t vx = v[instruction->x_register];
    byte_t vy = v[instruction->y_register];

    // Update PC conditionally
    if(vx != vy) { pc += 2; }
}

void instr_set_idx_register(Instruction* instruction) {
    idx = instruction->nnn_12baddress;
}

void instr_jump_with_offset_og(Instruction* instruction) {
    pc = instruction->nnn_12baddress + v[0x0];
}

void instr_jump_with_offset_new(Instruction* instruction) {
    pc = instruction->nnn_12baddress + v[instruction->x_register];
}

void instr_rand_register_x(Instruction* instruction) {
    // Generate a random number between 0 and 255 (1 byte)
    int max = 255; int min = 0; 
    byte_t random_num = rand() % (max - min + 1) + min;
    
    v[instruction->x_register] = instruction->nn_8bnumber & random_num;
}

void instr_display(Instruction* instruction) {
    // Start by fetching the vx and vy registries value modulo 64 and 32 (the same as doing & with dim - 1) respectively
    // We need the modulo because the starting position of the pixel should wrap
    // (according to the spec)
    byte_t vx = v[instruction->x_register] & (SCREEN_WIDTH - 1);
    byte_t vy = v[instruction->y_register] & (SCREEN_HEIGHT - 1);
    
    // Set the flag registry to 0. It will be set to 1 if
    // any pixels from the display went from 1 to 0 after this call
    v[0xF] = 0;

    // Get the number of rows that will be affected from the instruction
    nibble_t n_rows = instruction->n_4bnumber;

    for(int row = 0; row < n_rows; row++) {
        // Boundary check 
        if(vy >= SCREEN_HEIGHT) {
            break;
        }

        // Get the m-th byte of sprite data, counting from the address pointed by I 
        byte_t sprite_byte = memory[idx + row];

        // Iterate through the bits of the sprite byte and the display byte
        byte_t sprite_mask = 0x80;
        while(sprite_mask > 0) {
            // Boundary check
            if(vx >= SCREEN_WIDTH) {
                break;
            }

            // Get the corresponding bit in the sprite
            bit_t sprite_bit = sprite_byte & sprite_mask; // This will result either {sprite_mask} or 0

            // Get the corresponding bit in the display
            byte_t display_mask = 0x80 >> (vx % 8); // Right shifts 0x80 by (vx % 8) (the position of vx relative to the byte)
                                                    // That way we can mask correctly, not always starting at the beginning of the byte
            bit_t displ_bit = display[vy][vx / 8] & display_mask; // This will result either {display_mask} or 0

            // Update the display and the VF registry accordingly
            if(sprite_bit != 0) {
                if(displ_bit != 0) { // VF set only on collision
                    v[0xF] = 1;
                }
                display[vy][vx / 8] ^= display_mask; // Flips the corresponding bit (from 0 to 1 or from 1 to 0)
            }

            // Update the sprite mask
            sprite_mask /= 2;

            // Next pixel
            vx += 1;
        }

        // Next row and reset pixel position
        vy += 1;
        vx = v[instruction->x_register] & (SCREEN_WIDTH - 1);
    }
}

void instr_skip_if_key_in_register_x_pressed(Instruction* instruction) {
    if(keypad[v[instruction->x_register]] == 1) { pc += 2; }
}

void instr_skip_if_key_in_register_x_not_pressed(Instruction* instruction) {
    if(keypad[v[instruction->x_register]] == 0) { pc += 2; }
}

void instr_set_register_x_to_delay_timer(Instruction* instruction) {
    v[instruction->x_register] = delay_timer;
}

void instr_set_delay_timer_to_register_x(Instruction* instruction) {
    delay_timer = v[instruction->x_register];
}

void instr_set_sound_timer_to_register_x(Instruction* instruction) {
    sound_timer = v[instruction->x_register];
}

void instr_add_register_x_to_index(Instruction* instruction) {
    idx += v[instruction->x_register];
    v[0xF] = (idx > 0xFFF) ? 1 : 0;
}

void instr_get_key(Instruction* instruction) {
    for (int key = 0; key < 16; key++) {
        if (keypad[key] == 1) {
            v[instruction->x_register] = key;
            return;
        }
    }
    pc -= 2;
}

void instr_font_char(Instruction* instruction) {
    // Keep only the 4 lower bits
    nibble_t char_idx = v[instruction->x_register] & 0xF;
    
    // 0x50 + char_idx * 5 computes the memory address of the character's sprite. The fontset is
    // loaded at 0x50, and each glyph is 5 bytes tall (as declared in the spec), so
    // character N starts at 0x50 + N * 5
    idx = 0x50 + char_idx * 5;
}

void instr_binary_to_decimal(Instruction* instruction) {
    byte_t val = v[instruction->x_register];
    memory[idx]     = val / 100;
    memory[idx + 1] = (val / 10) % 10;
    memory[idx + 2] = val % 10;
}

void instr_store_in_mem_og(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        memory[idx + i] = v[i];
    }
}

void instr_store_in_mem_new(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        memory[idx++] = v[i];
    }
}

void instr_load_from_mem_og(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        v[i] = memory[idx + i];
    }
}

void instr_load_from_mem_new(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        v[i] = memory[idx++];
    }
}
