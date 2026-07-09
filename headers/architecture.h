#ifndef ARCHITECTURE_H
#define ARCHITECTURE_H

#include <stdint.h>
#include <stdlib.h>

#define SUCCESS 0
#define FAILURE -1
#define MEM_SIZE_B 4096
#define SCREEN_WIDTH  64
#define SCREEN_HEIGHT 32
#define BYTES_PER_ROW (SCREEN_WIDTH / 8)
#define TIMERS_FREQ_HZ 60
#define CPU_IPS 700
#define NS_PER_SECOND 1000000000L

typedef uint8_t byte_t;
typedef uint16_t mem_addr_t;
typedef uint16_t instruction_t;
typedef uint8_t nibble_t; // Since memory (in the host architecture, not CHIP-8) is byte-addressed, we can't use less than 8 bits
typedef uint8_t bit_t;    // Since memory (in the host architecture, not CHIP-8) is byte-addressed, we can't use less than 8 bits

extern byte_t memory[MEM_SIZE_B];   // Writable RAM memory (4KB)
extern byte_t fontset[16 * 5];      // Built-in font. Each font character is 4px wide by 5px tall
                                    // size is 16 x 5 because we have 16 characters of 5 bytes each 

// Every byte is a 8 pixels, so display is (SCREEN_WIDTH/8) x (SCREEN_HEIGHT) pixels 
// Every display sprite should be between 1 and 15 bytes tall (no width limitation besides memory size)
// 0 bits are considered transparent and 1 bits will 'flip' the pixels 
// in the location of the screen that it's drawn to
extern byte_t display[SCREEN_HEIGHT][BYTES_PER_ROW]; // Display screen representation. Updated at 60Hz

extern mem_addr_t pc;  // Program counter register. Starts at 0x200 by convention
extern mem_addr_t idx; // Index register. Used to point at memory addresses

extern long timers_period_ns;
extern long cpu_period_ns;

// Timer registers.
// As long as their value is above 0, they shoulkd be decremented by one 60 times per second (60 Hz)
// This is independent of the speed of the fetch/decode/execute loop
extern byte_t delay_timer;
extern byte_t sound_timer; // Should make a 'beep' as long as it's above 0

extern byte_t v[16]; // General-purpose value registers. Note: v[0xF] is also used as a flag register (set to 0 or 1)

// Usual LIFO data structure
// Used to call and return from subroutines only
// Originally in the same physical space as the RAM, but we'll manage it as its own separated memory space
typedef struct Stack Stack;
struct Stack {
    mem_addr_t *stack;
    void (*push)(Stack*, mem_addr_t);
    mem_addr_t (*pop)(Stack*);
    int top;
};

void push(Stack* s, mem_addr_t elem);
mem_addr_t pop(Stack* s);

extern Stack stack;

// Hexadecimal keypad
// It has 16 keys, labelled 0 through F 
// Physically it's arranged in a  4x4 grid
// When holding down a key, it makes the same 'beep' as the sound timer
extern byte_t keypad[16]; // 0 = up, 1 = down

#endif
