#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

// TODO: ADD CLOCKS
// TODO: MAYBE ADD A STRUCT FOR SMALLER BINARY TYPES?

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

void fetch(const byte_t* memory, mem_addr_t* pc, instruction_t* out_instruction) {
    // Read the instruction that the PC is pointing at
    // (every instruction is 2 bytes = 16 bits)
    // Merges the two bytes into one using a logic OR
    // The bitshift is performed to move the 8 bits of the first byte to the 
    // beginning of the 16 bits (2 bytes) instruction
    *out_instruction = (memory[*pc] << 8) | memory[*pc + 1];

    // Increment the PC (advance to the next 2 bytes)
    *pc += 2;
}

/*
(00E0)
Clear the entire screen. That is, set every bit (pixel) to 0
*/
void instr_clear_display() {
    memset(display, 0, sizeof display);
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
(1NNN)
*/
void instr_jump(Instruction* instruction) {
    pc = instruction->nnn_12baddress;
}

/*
(6XNN)
*/
void instr_set_register_x(Instruction* instruction) {
    v[instruction->x_register] = instruction->nn_8bnumber;
}

/*
(7XNN)
*/
void instr_add_val_register_x(Instruction* instruction) {
    v[instruction->x_register] += instruction->nn_8bnumber;
}

/*
(ANNN)
*/
void instr_set_idx_register(Instruction* instruction) {
    idx = instruction->nnn_12baddress;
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
        break;
    case 0x3:
        break;
    case 0x4:
        break;
    case 0x5:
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
        break;
    case 0x9:
        break;
    case 0xA:
        // Only one instruction with OP Code 0xA: Set Index
        instruction->nnn_12baddress = (nibble_2 << 8) | (nibble_3 << 4) | nibble_4;
        instr_set_idx_register(instruction);
        break;
    case 0xB:
        break;
    case 0xC:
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
        break;
    case 0xF:
        break;
    default:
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
    instruction_t instruction_to_be_executed_raw;
    for(int cycle = 0; cycle < 100; cycle++) {
        // Fetch the instruction to be executed and update the PC
        // Create an Instruction struct for the decode and execute phase
        fetch(memory, &pc, &instruction_to_be_executed_raw);
        Instruction instruction_to_be_executed = (Instruction){0};
        instruction_to_be_executed.instruction_raw = &instruction_to_be_executed_raw;

        // Decode & Execute
        // (grouped for simplicity)
        decode_and_execute(&instruction_to_be_executed);
    }

    _print_display_debug(display);

    return SUCCESS;
}