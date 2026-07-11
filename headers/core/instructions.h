#ifndef INSTRUCTIONS_H
#define INSTRUCTIONS_H

#include <stdbool.h>
#include "core/chip8.h"

#define INSTR_B_OG_BEHAVIOUR true
#define INSTR_8_LEFT_SHIFT_OG_BEHAVIOUR false
#define INSTR_8_RIGHT_SHIFT_OG_BEHAVIOUR false
#define INSTR_F_STORE_OG_BEHAVIOUR true
#define INSTR_F_LOAD_OG_BEHAVIOUR true

typedef struct {
    instruction_t instruction_raw;
    nibble_t x_register;
    nibble_t y_register;
    nibble_t n_4bnumber;
    byte_t nn_8bnumber;
    mem_addr_t nnn_12baddress;
} Instruction;

/*
(00E0)
Clear the entire display. That is, set every bit (pixel) to 0
*/
void instr_clear_display(Chip8 *chip8);

/*
(00EE)
Returns from a subroutine.
It does this by removing (“popping”) the last address from the stack and setting the PC to it
*/
void instr_return(Chip8 *chip8);

/*
(1NNN)
Simply set PC to NNN, causing the program to jump to that memory location
*/
void instr_jump(Chip8 *chip8, Instruction* instruction);

/*
(2NNN)
Calls the subroutine at memory location NNN.
The difference between a jump and a call is that this instruction should 
first push the current PC to the stack, so the subroutine can return later
*/
void instr_call_subroutine(Chip8 *chip8, Instruction* instruction);

/*
(3XNN)
Skip one instruction if the value in VX is equal to NN
*/
void instr_jump_cond_x_eq(Chip8 *chip8, Instruction* instruction);

/*
(4XNN)
Skip one instruction if the value in VX is not equal to NN
*/
void instr_jump_cond_x_neq(Chip8 *chip8, Instruction* instruction);

/*
(5XY0)
Skip one instruction if the values in VX and VY are equal
*/
void instr_jump_cond_x_y_eq(Chip8 *chip8, Instruction* instruction);

/*
(6XNN)
Set the register VX to the value NN
*/
void instr_set_register_x(Chip8 *chip8, Instruction* instruction);

/*
(7XNN)
Add the value NN to VX. Flag register VF is not affected by this instruction.
That is, no overflow detection
*/
void instr_add_val_register_x(Chip8 *chip8, Instruction* instruction);

/*
(8XY0)
VX is set to the value of VY
*/
void instr_set_register_x_to_register_y(Chip8 *chip8, Instruction* instruction);

/*
(8XY1)
VX is set to the bitwise/binary logical disjunction (OR) of VX and VY. VY is not affected
*/
void instr_or_register_x_register_y(Chip8 *chip8, Instruction* instruction);
        
/*
(8XY2)
VX is set to the bitwise/binary logical conjunction (AND) of VX and VY. VY is not affected
*/
void instr_and_register_x_register_y(Chip8 *chip8, Instruction* instruction);

/*
(8XY3)
VX is set to the bitwise/binary exclusive OR (XOR) of VX and VY. VY is not affected
*/
void instr_xor_register_x_register_y(Chip8 *chip8, Instruction* instruction);
        
/*
(8XY4)
VX is set to the value of VX plus the value of VY. VY is not affected.
This addition will affect the carry flag. If the result is larger than 255 (and thus overflows the 8-bit register VX), the flag register VF is set to 1. 
If it doesn’t overflow, VF is set to 0.
*/
void instr_add_register_x_register_y(Chip8 *chip8, Instruction* instruction);
        
/*
(8XY5)
Sets VX to the result of VX - VY.
This substraction will affect the carry flag. 
If the minuend (the first operand) is larger than or equal to the subtrahend (second operand), 
VF will be set to 1. If the subtrahend is larger, and we “underflow” the result, VF is set to 0
*/
void instr_sub_register_x_register_y_x_min_y(Chip8 *chip8, Instruction* instruction);
        
/*
(8XY6) (og)
Put the value of VY into VX, and then shift the value in VX 1 bit to the right.
VY is not affected, but the flag register VF is set to the bit that was shifted out
*/
void instr_right_shift_register_x_with_register_y_og(Chip8 *chip8, Instruction* instruction);

/*
(8XY6) (new)
Shift the value in VX 1 bit to the right.
VY is not used. The flag register VF is set to the bit that was shifted out
*/
void instr_right_shift_register_x_with_register_y_new(Chip8 *chip8, Instruction* instruction);
        
/*
(8XY7)
Sets VX to the result of VY - VX.
This substraction will affect the carry flag. 
If the minuend (the first operand) is larger than or equal to the subtrahend (second operand), 
VF will be set to 1. If the subtrahend is larger, and we “underflow” the result, VF is set to 0
*/
void instr_sub_register_x_register_y_y_min_x(Chip8 *chip8, Instruction* instruction);
        
/*
(8XYE) (og)
Put the value of VY into VX, and then shift the value in VX 1 bit to the left.
VY is not affected, but the flag register VF is set to the bit that was shifted out
*/
void instr_left_shift_register_x_with_register_y_og(Chip8 *chip8, Instruction* instruction);

/*
(8XYE) (new)
Shift the value in VX 1 bit to the left.
VY is not used. The flag register VF is set to the bit that was shifted out
*/
void instr_left_shift_register_x_with_register_y_new(Chip8 *chip8, Instruction* instruction);

/*
(9XY0)
Skip one instruction if the values in VX and VY are not equal
*/
void instr_jump_cond_x_y_neq(Chip8 *chip8, Instruction* instruction);

/*
(ANNN)
Sets the index register I to the value NNN
*/
void instr_set_idx_register(Chip8 *chip8, Instruction* instruction);

/*
(BNNN)
Jump to the address NNN plus the value in the register V0
*/
void instr_jump_with_offset_og(Chip8 *chip8, Instruction* instruction);

/*
(BXNN)
Jump to the address XNN, plus the value in the register VX
*/
void instr_jump_with_offset_new(Chip8 *chip8, Instruction* instruction);

/*
(CXNN)
Generates a random number, binary ANDs it with the value NN, and puts the result in VX
*/
void instr_rand_register_x(Chip8 *chip8, Instruction* instruction);

/*
(DXYN)
Draw an N pixels tall sprite from the memory location that the I index register is holding to the display, 
at the horizontal X coordinate in VX and the Y coordinate in VY. 
All the pixels that are “on” (1) in the sprite will flip the pixels on the display that it is drawn to (from left to right, from most to least significant bit). 
If any pixels on the display were turned “off” (0) by this, the VF flag register is set to 1. Otherwise, it’s set to 0.

The starting position of the sprite will wrap. In other words, an X coordinate of 5 is the same as an X of 68 (since the display is 64 pixels wide). 
Another way of saying it is that the coordinates are modulo (or binary AND) the size of the display (when counting from 0).

However, the actual drawing of the sprite should not wrap. 
If a sprite is drawn near the edge of the display, it should be clipped, and not wrap. 
The sprite should be partly drawn near the edge, and the other part should not reappear on the opposite side of the display.
*/
void instr_display(Chip8 *chip8, Instruction* instruction);

/*
(EX9E) 
Skip one instruction (increment PC by 2) if the key corresponding to the value in VX is pressed.
Since the keypad is hexadecimal, the valid values here are keys 0–F.
Don’t wait for input, just check if the key is currently being held down
*/
void instr_skip_if_key_in_register_x_pressed(Chip8 *chip8, Instruction* instruction);

/*
(EXA1)
Skips if the key corresponding to the value in VX is not pressed.
Since the keypad is hexadecimal, the valid values here are keys 0–F.
Don’t wait for input, just check if the key is currently being held down
*/
void instr_skip_if_key_in_register_x_not_pressed(Chip8 *chip8, Instruction* instruction);

/*
(FX07)
Sets VX to the current value of the delay timer
*/
void instr_set_register_x_to_delay_timer(Chip8 *chip8, Instruction* instruction);

/*
(FX15)
Sets the delay timer to the value in VX
*/
void instr_set_delay_timer_to_register_x(Chip8 *chip8, Instruction* instruction);

/*
(FX18)
Sets the sound timer to the value in VX
*/
void instr_set_sound_timer_to_register_x(Chip8 *chip8, Instruction* instruction);

/*
(FX1E)
The index register I will get the value in VX added to it.
This does not affect VF on overflow on the original COSMAC VIP. 
However, it seems that some interpreters set VF to 1 if I 
“overflows” from 0FFF to above 1000 (outside the normal addressing range).
The previous is the CHIP-8 interpreter behaviour for Amiga.
We implement the Amiga behaviour
*/
void instr_add_register_x_to_index(Chip8 *chip8, Instruction* instruction);

/*
(FX0A)
“Blocks”; it stops executing instructions and waits for key input (or loops forever, unless a key is pressed).
In other words, PC should be decremented again here unless a key is pressed. 
Although this instruction stops the program from executing further instructions, 
the timers (delay timer and sound timer) should still be decreased while it’s waiting.
If a key is pressed while this instruction is waiting for input, its hexadecimal value will be put in VX and execution continues.
On the original COSMAC VIP, the key was only registered when it was pressed and then released
*/
void instr_get_key(Chip8 *chip8, Instruction* instruction);

/*
(FX29)
The index register I is set to the address of the hexadecimal character in VX.
An 8-bit register can hold two hexadecimal numbers, but this would only point to one character. 
The original COSMAC VIP interpreter just took the last nibble of VX and used that as the character
*/
void instr_font_char(Chip8 *chip8, Instruction* instruction);

/*
(FX33)
This instruction takes the number in VX (which is one byte) and converts it to three decimal digits, 
storing these digits in memory at the address in the index register I. 
For example, if VX contains 156 (or 9C in hexadecimal), 
it would put the number 1 at the address in I, 5 in address I + 1, and 6 in address I + 2.
*/
void instr_binary_to_decimal(Chip8 *chip8, Instruction* instruction);

/*
(FX55) (og)
The value of each variable register from V0 to VX inclusive (if X is 0, then only V0) 
will be stored in successive memory addresses, starting with the one that’s stored in I. 
V0 will be stored at the address in I, V1 will be stored in I + 1, 
and so on, until VX is stored in I + X.
I is not incremented during this instruction
*/
void instr_store_in_mem_og(Chip8 *chip8, Instruction* instruction);

/*
(FX55) (new)
The value of each variable register from V0 to VX inclusive (if X is 0, then only V0) 
will be stored in successive memory addresses, starting with the one that’s stored in I. 
V0 will be stored at the address in I, V1 will be stored in I + 1, 
and so on, until VX is stored in I + X.
I is incremented during this instruction
*/
void instr_store_in_mem_new(Chip8 *chip8, Instruction* instruction);

/*
(FX65) (og)
Takes the value stored at the memory addresses I to I + X (if X is 0, then only I)
and loads them into the variable registers from V0 to VX inclusive.
I is not incremented during this instruction
*/
void instr_load_from_mem_og(Chip8 *chip8, Instruction* instruction);

/*
(FX65) (new)
Takes the value stored at the memory addresses I to I + X (if X is 0, then only I)
and loads them into the variable registers from V0 to VX inclusive.
I is incremented during this instruction
*/
void instr_load_from_mem_new(Chip8 *chip8, Instruction* instruction);

#endif
