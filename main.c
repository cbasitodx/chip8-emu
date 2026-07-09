#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

// TODO: READ KEYBOARD SOMEHOW
// TODO: IMPLEMENT SOUND TIMER BEEP
// TODO: IMPLEMENT A COOL SCREEN
// TODO: ADD ARGUMENT PARSING FOR OLD AND NEW FEATURES OF THE CHIP 8 (FLAGS)
// TODO: ADD ERRORS FOR DEBUGGING
// TODO: CLEANUP THE WHOLE THING...
/*
TAKE A LOOK AT THIS:

Shouldn't instr_get_ket be subject to a very fast keyboard stroke that does not gets       
registered because we are looping?                                                            

--

You're right to flag it, but the concern is actually the reverse of what you'd expect. With pc
-= 2, the instruction keeps re-executing every cycle until a key is detected — so a fast
stroke won't be missed, you're actively polling. The real problem is the opposite:

The current code fires the moment a key is pressed down. The COSMAC VIP spec says it should
only register on release (press + release). That means:

- With the current code, if VX holds key 5 and there's another FX0A right after, it may
immediately trigger again because key 5 is still physically held.
- To fix it properly, you need a two-phase state machine: wait until a key goes from up →
down, then wait until it goes from down → up, then register it and advance.

That requires tracking the previous keypad state (a keypad_prev[16] array), which the current
architecture doesn't have yet.
*/

// TODO (OPTIONAL): ADD DEBUG CAPABILITIES


// ** SPECS FETCHED FROM: https://tobiasvl.github.io/blog/write-a-chip-8-emulator/#stack ** //
/*
EXTRA INFO:
    - Endianness: Big Endian (most significant byte is stored at the lowest memory position. This is the "natural" order when reading)
*/

#define MEM_SIZE_B 4096
#define SCREEN_WIDTH  64
#define SCREEN_HEIGHT 32
#define BYTES_PER_ROW (SCREEN_WIDTH / 8)
#define SUCCESS 0
#define FAILURE -1
#define INSTR_B_OG_BEHAVIOUR true
#define INSTR_8_LEFT_SHIFT_OG_BEHAVIOUR true
#define INSTR_8_RIGHT_SHIFT_OG_BEHAVIOUR true
#define INSTR_F_STORE_OG_BEHAVIOUR true
#define INSTR_F_LOAD_OG_BEHAVIOUR true
#define TIMERS_FREQ_HZ 60
#define CPU_IPS 700
#define NS_PER_SECOND 1000000000L

typedef uint8_t byte_t;
typedef uint16_t mem_addr_t;
typedef uint16_t instruction_t;
typedef uint8_t nibble_t; // Since memory (in the host architecture, not CHIP-8) is byte-addressed, we can't use less than 8 bits
typedef uint8_t bit_t;    // Since memory (in the host architecture, not CHIP-8) is byte-addressed, we can't use less than 8 bits

byte_t memory[MEM_SIZE_B] = {0}; // Writable RAM memory (4KB)
byte_t fontset[] = { // Built-in font. Each font character is 4px wide by 5px tall
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F 
};

/* 
    A little example of how to read the font file:

    0: 0xF0, 0x90, 0x90, 0x90, 0xF0

    11111000 (0xF0)
    10010000 (0x90)
    10010000 (0x90)
    10010000 (0x90)
    11110000 (0xF0)

    1: 0x20, 0x60, 0x20, 0x20, 0x70

    00100000 (0x20)
    01100000 (0x60)
    00100000 (0x20)
    00100000 (0x20)
    01110000 (0x70)

    2: 0xF0, 0x10, 0xF0, 0x80, 0xF0

    11110000 (0xF0)
    00010000 (0x10)
    11110000 (0xF0)
    10000000 (0x80)
    11110000 (0xF0)
*/

// Every byte is a 8 pixels, so display is (SCREEN_WIDTH/8) x (SCREEN_HEIGHT) pixels 
// Every display sprite should be between 1 and 15 bytes tall (no width limitation besides memory size)
// 0 bits are considered transparent and 1 bits will 'flip' the pixels 
// in the location of the screen that it's drawn to
byte_t display[SCREEN_HEIGHT][BYTES_PER_ROW]; // Display screen representation. Updated at 60Hz

mem_addr_t pc = 0x200; // Program counter register. Starts at 0x200 by convention
mem_addr_t idx = 0x0; // Index register. Used to point at memory addresses

long timers_period_ns = NS_PER_SECOND / TIMERS_FREQ_HZ;
long cpu_period_ns = NS_PER_SECOND / CPU_IPS;

// Timer registers.
// As long as their value is above 0, they shoulkd be decremented by one 60 times per second (60 Hz)
// This is independent of the speed of the fetch/decode/execute loop
byte_t delay_timer;
byte_t sound_timer; // Should make a 'beep' as long as it's above 0

byte_t v[16]; // General-purpose value registers. Note: v[0xF] is also used as a flag register (set to 0 or 1)

typedef struct Stack Stack;
struct Stack {
    mem_addr_t *stack;
    void (*push)(Stack*, mem_addr_t);
    mem_addr_t (*pop)(Stack*);
    int top;
};
mem_addr_t s[16];
void push(Stack* s, mem_addr_t elem) {
    s->stack[++s->top] = elem;
}
mem_addr_t pop(Stack* s) {
    return s->stack[s->top--];
}

// Usual LIFO data structure
// Used to call and return from subroutines only
// Originally in the same physical space as the RAM, but we'll manage it as its own separated memory space
Stack stack = {s, push, pop, -1};

// Hexadecimal keypad
// It has 16 keys, labelled 0 through F 
// Physically it's arranged in a  4x4 grid
// When holding down a key, it makes the same 'beep' as the sound timer
byte_t keypad[16]; // 0 = up, 1 = down

typedef struct {
    instruction_t* instruction_raw;
    nibble_t x_register;
    nibble_t y_register;
    nibble_t n_4bnumber;
    byte_t nn_8bnumber;
    mem_addr_t nnn_12baddress;
} Instruction;

void _print_mem_debug(const byte_t* memory) {
    for(int i = 0; i < MEM_SIZE_B; i++) {
        printf("%02X ", memory[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }

    return;
}

void _print_display_debug(const byte_t disp[SCREEN_HEIGHT][BYTES_PER_ROW]) {
    for(int row = 0; row < SCREEN_HEIGHT; row++) {
        for(int col = 0; col < BYTES_PER_ROW; col++) {
            byte_t b = disp[row][col];
            for(int bit = 7; bit >= 0; bit--) {
                printf("%c", (b >> bit) & 1 ? '#' : '.');
            }
        }
        printf("\n");
    }
}

bool is_valid_file_path(const char* path) {
    return access(path, F_OK) == 0; // 0 is success
}

int load_rom_in_memory(const char* rom_path) {
    FILE* stream = fopen(rom_path, "rb");
    if(stream == NULL) {
        return FAILURE;
    }

    // Load the ROM in memory
    fread(
        (memory + pc),   // We start loading the ROM at the beginning of the PC,
        sizeof(byte_t),  // and what we'll be loading is of the size of a byte.
        MEM_SIZE_B - pc, // We'll be loading MEM_SIZE_B - pc of those bytes.
        stream           // This is the target buffer
    );
    
    // Fail if EOF was not reached: either an I/O error occurred, or the ROM
    // is larger than the available memory buffer and was silently truncated
    if(feof(stream) == 0) {
        fclose(stream);
        return FAILURE;
    }

    fclose(stream);
    return SUCCESS;
}

void fetch(instruction_t* out_instruction) {
    // Read the instruction that the PC is pointing at
    // (every instruction is 2 bytes = 16 bits)
    // Merges the two bytes into one using a logic OR
    // The bitshift is performed to move the 8 bits of the first byte to the 
    // beginning of the 16 bits (2 bytes) instruction
    *out_instruction = (memory[pc] << 8) | memory[pc + 1];

    // Increment the PC (advance to the next 2 bytes)
    pc += 2;
}

/*
(00E0)
Clear the entire screen. That is, set every bit (pixel) to 0
*/
void instr_clear_display() {
    memset(display, 0, sizeof display);
}

/*
(00EE)
Returns from a subroutine.
It does this by removing (“popping”) the last address from the stack and setting the PC to it
*/
void instr_return() {
    mem_addr_t stack_head = stack.pop(&stack);
    pc = stack_head;
}

/*
(1NNN)
Simply set PC to NNN, causing the program to jump to that memory location
*/
void instr_jump(Instruction* instruction) {
    pc = instruction->nnn_12baddress;
}

/*
(2NNN)
Calls the subroutine at memory location NNN.
The difference between a jump and a call is that this instruction should 
first push the current PC to the stack, so the subroutine can return later
*/
void instr_call_subroutine(Instruction* instruction) {
    stack.push(&stack, pc);
    pc = instruction->nnn_12baddress;
}

/*
(3XNN)
Skip one instruction if the value in VX is equal to NN
*/
void instr_jump_cond_x_eq(Instruction* instruction) {
    // Fetch VX
    register_t vx = v[instruction->x_register];

    // Update PC conditionally
    if(vx == instruction->nn_8bnumber) { pc += 2; }
}

/*
(4XNN)
Skip one instruction if the value in VX is not equal to NN
*/
void instr_jump_cond_x_neq(Instruction* instruction) {
    // Fetch VX
    register_t vx = v[instruction->x_register];

    // Update PC conditionally
    if(vx != instruction->nn_8bnumber) { pc += 2; }
}

/*
(5XY0)
Skip one instruction if the values in VX and VY are equal
*/
void instr_jump_cond_x_y_eq(Instruction* instruction) {
    // Fetch VX and VY
    register_t vx = v[instruction->x_register];
    register_t vy = v[instruction->y_register];

    // Update PC conditionally
    if(vx == vy) { pc += 2; }
}

/*
(6XNN)
Set the register VX to the value NN
*/
void instr_set_register_x(Instruction* instruction) {
    v[instruction->x_register] = instruction->nn_8bnumber;
}

/*
(7XNN)
Add the value NN to VX. Flag register VF is not affected by this instruction.
That is, no overflow detection
*/
void instr_add_val_register_x(Instruction* instruction) {
    v[instruction->x_register] += instruction->nn_8bnumber;
}

/*
(8XY0)
VX is set to the value of VY
*/
void instr_set_register_x_to_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->y_register];
}

/*
(8XY1)
VX is set to the bitwise/binary logical disjunction (OR) of VX and VY. VY is not affected
*/
void instr_or_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] | v[instruction->y_register];
}
        
/*
(8XY2)
VX is set to the bitwise/binary logical conjunction (AND) of VX and VY. VY is not affected
*/
void instr_and_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] & v[instruction->y_register];
}

/*
(8XY3)
VX is set to the bitwise/binary exclusive OR (XOR) of VX and VY. VY is not affected
*/
void instr_xor_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] ^ v[instruction->y_register];
}
        
/*
(8XY4)
VX is set to the value of VX plus the value of VY. VY is not affected.
This addition will affect the carry flag. If the result is larger than 255 (and thus overflows the 8-bit register VX), the flag register VF is set to 1. 
If it doesn’t overflow, VF is set to 0.
*/
void instr_add_register_x_register_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] + v[instruction->y_register];
    
    // Overflow checking
    if(v[instruction->x_register] + v[instruction->y_register] > 255) { v[0xF] = 1; }
    else { v[0xF] = 0; }
}
        
/*
(8XY5)
Sets VX to the result of VX - VY.
This substraction will affect the carry flag. 
If the minuend (the first operand) is larger than or equal to the subtrahend (second operand), 
VF will be set to 1. If the subtrahend is larger, and we “underflow” the result, VF is set to 0
*/
void instr_sub_register_x_register_y_x_min_y(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->x_register] - v[instruction->y_register];
    
    // Underflow checking
    if(v[instruction->x_register] >= v[instruction->y_register]) { v[0xF] = 1; }
    else { v[0xF] = 0; }
}
        
/*
(8XY6) (og)
Put the value of VY into VX, and then shift the value in VX 1 bit to the right.
VY is not affected, but the flag register VF is set to the bit that was shifted out
*/
void instr_right_shift_register_x_with_register_y_og(Instruction* instruction) {
    // Put the value of VY into VX
    v[instruction->x_register] = v[instruction->y_register];
    
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the right
    v[instruction->x_register] = v[instruction->x_register] >> 1;   
}

/*
(8XY6) (new)
Shift the value in VX 1 bit to the right.
VY is not used. The flag register VF is set to the bit that was shifted out
*/
void instr_right_shift_register_x_with_register_y_new(Instruction* instruction) {
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the right
    v[instruction->x_register] = v[instruction->x_register] >> 1;    
}
        
/*
(8XY7)
Sets VX to the result of VY - VX.
This substraction will affect the carry flag. 
If the minuend (the first operand) is larger than or equal to the subtrahend (second operand), 
VF will be set to 1. If the subtrahend is larger, and we “underflow” the result, VF is set to 0
*/
void instr_sub_register_x_register_y_y_min_x(Instruction* instruction) {
    v[instruction->x_register] = v[instruction->y_register] - v[instruction->x_register];
    
    // Underflow checking
    if(v[instruction->y_register] >= v[instruction->x_register]) { v[0xF] = 1; }
    else { v[0xF] = 0; }
}
        
/*
(8XYE) (og)
Put the value of VY into VX, and then shift the value in VX 1 bit to the left.
VY is not affected, but the flag register VF is set to the bit that was shifted out
*/
void instr_left_shift_register_x_with_register_y_og(Instruction* instruction) {
    // Put the value of VY into VX
    v[instruction->x_register] = v[instruction->y_register];
    
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the left
    v[instruction->x_register] = v[instruction->x_register] << 1;    
}

/*
(8XYE) (new)
Shift the value in VX 1 bit to the left.
VY is not used. The flag register VF is set to the bit that was shifted out
*/
void instr_left_shift_register_x_with_register_y_new(Instruction* instruction) {
    // Set VF to the bit that is about to be shifted
    v[0XF] = v[instruction->x_register] % 2;
    
    // Shift 1 bit to the left
    v[instruction->x_register] = v[instruction->x_register] << 1;    
}

/*
(9XY0)
Skip one instruction if the values in VX and VY are not equal
*/
void instr_jump_cond_x_y_neq(Instruction* instruction) {
    // Fetch VX and VY
    register_t vx = v[instruction->x_register];
    register_t vy = v[instruction->y_register];

    // Update PC conditionally
    if(vx != vy) { pc += 2; }
}

/*
(ANNN)
Sets the index register I to the value NNN
*/
void instr_set_idx_register(Instruction* instruction) {
    idx = instruction->nnn_12baddress;
}

/*
(BNNN)
Jump to the address NNN plus the value in the register V0
*/
void instr_jump_with_offset_og(Instruction* instruction) {
    pc = instruction->nnn_12baddress + v[0x0];
}

/*
(BXNN)
Jump to the address XNN, plus the value in the register VX
*/
void instr_jump_with_offset_new(Instruction* instruction) {
    pc = instruction->nnn_12baddress + v[instruction->x_register];
}

/*
(CXNN)
Generates a random number, binary ANDs it with the value NN, and puts the result in VX
*/
void instr_rand_register_x(Instruction* instruction) {
    // Generate a random number between 0 and 255 (1 byte)
    int max = 255; int min = 0; 
    byte_t random_num = rand() % (max - min + 1) + min;
    
    v[instruction->x_register] = instruction->nn_8bnumber & random_num;
}

/*
(DXYN)
Draw an N pixels tall sprite from the memory location that the I index register is holding to the screen, 
at the horizontal X coordinate in VX and the Y coordinate in VY. 
All the pixels that are “on” (1) in the sprite will flip the pixels on the screen that it is drawn to (from left to right, from most to least significant bit). 
If any pixels on the screen were turned “off” (0) by this, the VF flag register is set to 1. Otherwise, it’s set to 0.

The starting position of the sprite will wrap. In other words, an X coordinate of 5 is the same as an X of 68 (since the screen is 64 pixels wide). 
Another way of saying it is that the coordinates are modulo (or binary AND) the size of the display (when counting from 0).

However, the actual drawing of the sprite should not wrap. 
If a sprite is drawn near the edge of the screen, it should be clipped, and not wrap. 
The sprite should be partly drawn near the edge, and the other part should not reappear on the opposite side of the screen.
*/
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

/*
(EX9E) 
Skip one instruction (increment PC by 2) if the key corresponding to the value in VX is pressed.
Since the keypad is hexadecimal, the valid values here are keys 0–F.
Don’t wait for input, just check if the key is currently being held down
*/
void instr_skip_if_key_in_register_x_pressed(Instruction* instruction) {
    if(keypad[v[instruction->x_register]] == 1) { pc += 2; }
}

/*
(EXA1)
Skips if the key corresponding to the value in VX is not pressed.
Since the keypad is hexadecimal, the valid values here are keys 0–F.
Don’t wait for input, just check if the key is currently being held down
*/
void instr_skip_if_key_in_register_x_not_pressed(Instruction* instruction) {
    if(keypad[v[instruction->x_register]] == 0) { pc += 2; }
}

/*
(FX07)
Sets VX to the current value of the delay timer
*/
void instr_set_register_x_to_delay_timer(Instruction* instruction) {
    
}

/*
(FX15)
Sets the delay timer to the value in VX
*/
void instr_set_delay_timer_to_register_x(Instruction* instruction) {
    delay_timer = v[instruction->x_register];
}

/*
(FX18)
Sets the sound timer to the value in VX
*/
void instr_set_sound_timer_to_register_x(Instruction* instruction) {
    sound_timer = v[instruction->x_register];
}

/*
(FX1E)
The index register I will get the value in VX added to it.
This does not affect VF on overflow on the original COSMAC VIP. 
However, it seems that some interpreters set VF to 1 if I 
“overflows” from 0FFF to above 1000 (outside the normal addressing range).
The previous is the CHIP-8 interpreter behaviour for Amiga.
We implement the Amiga behaviour
*/
void instr_add_register_x_to_index(Instruction* instruction) {
    idx += v[instruction->x_register];
    v[0xF] = (idx > 0xFFF) ? 1 : 0;
}

/*
(FX0A)
“Blocks”; it stops executing instructions and waits for key input (or loops forever, unless a key is pressed).
In other words, PC should be decremented again here unless a key is pressed. 
Although this instruction stops the program from executing further instructions, 
the timers (delay timer and sound timer) should still be decreased while it’s waiting.
If a key is pressed while this instruction is waiting for input, its hexadecimal value will be put in VX and execution continues.
On the original COSMAC VIP, the key was only registered when it was pressed and then released
*/
void instr_get_key(Instruction* instruction) {
    for (int key = 0; key < 16; key++) {
        if (keypad[key] == 1) {
            v[instruction->x_register] = key;
            return;
        }
    }
    pc -= 2;
}

/*
(FX29)
The index register I is set to the address of the hexadecimal character in VX.
An 8-bit register can hold two hexadecimal numbers, but this would only point to one character. 
The original COSMAC VIP interpreter just took the last nibble of VX and used that as the character
*/
void instr_font_char(Instruction* instruction) {
    // Keep only the 4 lower bits
    nibble_t char_idx = v[instruction->x_register] & 0xF;
    
    // 0x50 + char_idx * 5 computes the memory address of the character's sprite. The fontset is
    // loaded at 0x50, and each glyph is 5 bytes tall (as declared in the spec), so
    // character N starts at 0x50 + N * 5
    idx = 0x50 + char_idx * 5;
}

/*
(FX33)
This instruction takes the number in VX (which is one byte) and converts it to three decimal digits, 
storing these digits in memory at the address in the index register I. 
For example, if VX contains 156 (or 9C in hexadecimal), 
it would put the number 1 at the address in I, 5 in address I + 1, and 6 in address I + 2.
*/
void instr_binary_to_decimal(Instruction* instruction) {
    byte_t val = v[instruction->x_register];
    memory[idx]     = val / 100;
    memory[idx + 1] = (val / 10) % 10;
    memory[idx + 2] = val % 10;
}

/*
(FX55) (og)
The value of each variable register from V0 to VX inclusive (if X is 0, then only V0) 
will be stored in successive memory addresses, starting with the one that’s stored in I. 
V0 will be stored at the address in I, V1 will be stored in I + 1, 
and so on, until VX is stored in I + X.
I is not incremented during this instruction
*/
void instr_store_in_mem_og(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        memory[idx + i] = v[i];
    }
}

/*
(FX55) (new)
The value of each variable register from V0 to VX inclusive (if X is 0, then only V0) 
will be stored in successive memory addresses, starting with the one that’s stored in I. 
V0 will be stored at the address in I, V1 will be stored in I + 1, 
and so on, until VX is stored in I + X.
I is incremented during this instruction
*/
void instr_store_in_mem_new(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        memory[idx++] = v[i];
    }
}

/*
(FX65) (og)
Takes the value stored at the memory addresses I to I + X (if X is 0, then only I)
and loads them into the variable registers from V0 to VX inclusive.
I is not incremented during this instruction
*/
void instr_load_from_mem_og(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        v[i] = memory[idx + i];
    }
}

/*
(FX65) (new)
Takes the value stored at the memory addresses I to I + X (if X is 0, then only I)
and loads them into the variable registers from V0 to VX inclusive.
I is incremented during this instruction
*/
void instr_load_from_mem_new(Instruction* instruction) {
    nibble_t x = instruction->x_register;
    for (int i = 0; i <= x; i++) {
        v[i] = memory[idx++];
    }
}

void decode_and_execute(Instruction* instruction) {
    // Break the 2 bytes of the (raw) instruction into 4 nibbles
    // A nibble is half a byte, so 4 bits each
    instruction_t raw = *(instruction->instruction_raw);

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
            // Clear screen
            instr_clear_display();
            break;

        case 0x0EE:
            // Return
            instr_return();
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
        instr_jump(instruction);
        break;
    case 0x2:
        // Only one instruction with OP Code 0x2: Call subroutine
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        instr_call_subroutine(instruction);
        break;
    case 0x3:
        // Only one instruction with OP Code 0x3: Skip conditionally (x eq)
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_jump_cond_x_eq(instruction);
        break;
    case 0x4:
        // Only one instruction with OP Code 0x4: Skip conditionally (x neq)
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_jump_cond_x_neq(instruction);
        break;
    case 0x5:
        // Only one instruction with OP Code 0x5: Skip conditionally (x & y eq)
        instruction->x_register = nibble_2;
        instruction->y_register = nibble_3;
        instr_jump_cond_x_y_eq(instruction);
        break;
    case 0x6:
        // Only one instruction with OP Code 0x6: Set
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_set_register_x(instruction);
        break;
    case 0x7:
        // Only one instruction with OP Code 0x7: Add
        // NOTE: This instruction does not affects the flag registry VF in case of an overflow
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_add_val_register_x(instruction);
        break;
    case 0x8:
        // This is needed by all of the 0x8... instructions
        instruction->x_register = nibble_2;
        instruction->y_register = nibble_3;
        switch (nibble_4)
        {
        case 0x0:
            instr_set_register_x_to_register_y(instruction);
            break;
        
        case 0x1:
            instr_or_register_x_register_y(instruction);
            break;
        
        case 0x2:
            instr_and_register_x_register_y(instruction);
            break;    
        
        case 0x3:
            instr_xor_register_x_register_y(instruction);
            break;
        
        case 0x4:
            instr_add_register_x_register_y(instruction);
            break;
        
        case 0x5:
            instr_sub_register_x_register_y_x_min_y(instruction);
            break;
        
        case 0x6:
            if(INSTR_8_RIGHT_SHIFT_OG_BEHAVIOUR) {
                instr_left_shift_register_x_with_register_y_og(instruction);
            } else {
                instr_left_shift_register_x_with_register_y_new(instruction);
            }
            break;
        
        case 0x7:
            instr_sub_register_x_register_y_y_min_x(instruction);
            break;
        
        case 0xE:
            if(INSTR_8_LEFT_SHIFT_OG_BEHAVIOUR) {
                instr_right_shift_register_x_with_register_y_og(instruction);
            } else {
                instr_right_shift_register_x_with_register_y_new(instruction);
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
        instr_jump_cond_x_y_neq(instruction);
        break;
    case 0xA:
        // Only one instruction with OP Code 0xA: Set Index
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        instr_set_idx_register(instruction);
        break;
    case 0xB:
        // Only one instruction with OP Code 0xB: Jump with offset
        // This instruction can behave in two ways: Either BNNN or BXNN
        // This is controlled by the flag B_INSTR_BEHAVIOUR
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        if(INSTR_B_OG_BEHAVIOUR) {
            instr_jump_with_offset_og(instruction);
        } 
        else {
            instruction->x_register = nibble_2;
            instr_jump_with_offset_new(instruction);
        }
        break;
    case 0xC:
        // Only one instruction with OP Code 0xC: Random
        instruction->x_register = nibble_2;
        instruction->nn_8bnumber = (nibble_3 << 4) | nibble_4;
        instr_rand_register_x(instruction);
        break;
    case 0xD:
        // Only one instruction with OP Code 0xD: Display
        // NOTE: This intruction does affects the flag registry VF
        instruction->x_register = nibble_2;
        instruction->y_register = nibble_3;
        instruction->n_4bnumber = nibble_4;
        instr_display(instruction);
        break;
    case 0xE:
        // This is needed by all of the 0xE... instructions
        instruction->x_register = nibble_2;
        switch ((nibble_3 << 4) | nibble_4)
        {
        case 0x9E:
            instr_skip_if_key_in_register_x_pressed(instruction);
            break;
        
        case 0xA1:
            instr_skip_if_key_in_register_x_not_pressed(instruction);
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
            instr_set_register_x_to_delay_timer(instruction);
            break;
        
        case 0x15:
            instr_set_delay_timer_to_register_x(instruction);
            break;
        
        case 0x18:
            instr_set_sound_timer_to_register_x(instruction);
            break;
        
        // Note: no instruction to read sound timer.
        // It beeps as long as it's above 0

        case 0x1E:
            instr_add_register_x_to_index(instruction);
            break;
        
        case 0x0A:
            instr_get_key(instruction);
            break;

        case 0x29:
            instr_font_char(instruction);
            break;

        case 0x33:
            instr_binary_to_decimal(instruction);
            break;

        case 0x55:
            if(INSTR_F_STORE_OG_BEHAVIOUR) {
                instr_store_in_mem_og(instruction);
            } else {
                instr_store_in_mem_new(instruction);
            }
            break;

        case 0x65:
            if(INSTR_F_LOAD_OG_BEHAVIOUR) {
                instr_load_from_mem_og(instruction);
            } else {
                instr_load_from_mem_new(instruction);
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

int main(int argc, char *argv[]) {
    if(argc < 2) {
        printf("[CHIP-8 EMU]: Expected a ROM file path.\n");
        return FAILURE;
    }
    else if(argc > 2) {
        printf("[CHIP-8 EMU]: Too many arguments.\n");
        return FAILURE;
    }
    
    // argc == 2
    
    // Memory initialization
    // Load the font in memory in the range 0x50-0x9F by popular convention
    for (int i = 0; i < sizeof(fontset); i++) {
        memory[0x50 + i] = fontset[i];
    }

    // Try to load the ROM in memory
    const char *rom_path = argv[1];
    if(!is_valid_file_path(rom_path)) {
        printf("[CHIP-8 EMU]: Invalid ROM file path.\n");
        return FAILURE;
    }
    if(load_rom_in_memory(rom_path) == FAILURE) {
        return FAILURE;
    }

    // Fetch/decode/execute loop
    // This loop should run at CPU_IPS instructions per second (less than the host CPU where this emulator is running),
    // and the clocks should be updated at a rate of 60Hz (decreased in 1 60 times per second)
    // To do that, we start by fetching the current time
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC,&now);

    // The next fetch-decode-execute cycle should be after cpu_period_ns.
    // Initialize it safely
    struct timespec next_fetch_decode_exec_update = now;
    next_fetch_decode_exec_update.tv_nsec += cpu_period_ns;
    if(next_fetch_decode_exec_update.tv_nsec >= NS_PER_SECOND) {
        next_fetch_decode_exec_update.tv_sec += 1;
        next_fetch_decode_exec_update.tv_nsec -= NS_PER_SECOND;
    }

    // The next timer update should be after system_period_ns
    // Initialize it safely
    struct timespec next_timers_update = now;
    next_timers_update.tv_nsec += timers_period_ns;
    if(next_timers_update.tv_nsec >= NS_PER_SECOND) {
        next_timers_update.tv_sec += 1;
        next_timers_update.tv_nsec -= NS_PER_SECOND;
    }

    instruction_t instruction_to_be_executed_raw;
    while(true) {
        // Check if we are due for a fetch-decode-execute
        // We use a while so we can execute all overdue instructions in case of falling behind the 
        // intended execution speed
        clock_gettime(CLOCK_MONOTONIC,&now);
        while(
            next_fetch_decode_exec_update.tv_sec < now.tv_sec ||
            (
                next_fetch_decode_exec_update.tv_sec == now.tv_sec &&
                next_fetch_decode_exec_update.tv_nsec <= now.tv_nsec
            )
        ) {
            // Fetch the instruction to be executed and update the PC
            // Create an Instruction struct for the decode and execute phase
            fetch(&instruction_to_be_executed_raw);
            Instruction instruction_to_be_executed = (Instruction){0};
            instruction_to_be_executed.instruction_raw = &instruction_to_be_executed_raw;

            // Decode & Execute (grouped for simplicity)
            decode_and_execute(&instruction_to_be_executed);

            // Advance to the next cpu fetch-decode-execute cycle
            next_fetch_decode_exec_update.tv_nsec += cpu_period_ns;

            // Normalize to avoid nanoseconds overflow
            if(next_fetch_decode_exec_update.tv_nsec >= NS_PER_SECOND) {
                next_fetch_decode_exec_update.tv_sec += 1;
                next_fetch_decode_exec_update.tv_nsec -= NS_PER_SECOND;
            }
        }

        // Check if we are due for a timer update.
        // We use a while so we can execute all overdue instructions in case of falling behind the 
        // intended execution speed
        clock_gettime(CLOCK_MONOTONIC,&now);
        while(
            next_timers_update.tv_sec < now.tv_sec ||
            (
                next_timers_update.tv_sec == now.tv_sec &&
                next_timers_update.tv_nsec <= now.tv_nsec
            )
        ) {
            // Update timers
            if(delay_timer > 0) delay_timer -= 1;
            if(sound_timer > 0) sound_timer -= 1;

            // Advance to the next timers update
            next_timers_update.tv_nsec += timers_period_ns;

            // Normalize to avoid nanoseconds overflow
            if(next_timers_update.tv_nsec >= NS_PER_SECOND) {
                next_timers_update.tv_sec += 1;
                next_timers_update.tv_nsec -= NS_PER_SECOND;
            }
        }

        // Calculate when is the next update due and sleep until then
        clock_gettime(CLOCK_MONOTONIC, &now);
        struct timespec next_update;
        if (
            next_fetch_decode_exec_update.tv_sec < next_timers_update.tv_sec ||
            (
                next_fetch_decode_exec_update.tv_sec == next_timers_update.tv_sec &&
                next_fetch_decode_exec_update.tv_nsec <= next_timers_update.tv_nsec
            )
        ) {
            next_update = next_fetch_decode_exec_update;
        } else {
            next_update = next_timers_update;
        }

        struct timespec sleep_time = {
            .tv_sec = next_update.tv_sec - now.tv_sec,
            .tv_nsec = next_update.tv_nsec - now.tv_nsec
        };

        if(sleep_time.tv_nsec < 0) {
            sleep_time.tv_sec -= 1;
            sleep_time.tv_nsec += NS_PER_SECOND;
        }

        if(sleep_time.tv_sec > 0 || sleep_time.tv_nsec > 0) {
            nanosleep(&sleep_time, NULL);
        }
        
        // // TODO: REMOVE
        // _print_display_debug(display);
    }

    return SUCCESS;
}
