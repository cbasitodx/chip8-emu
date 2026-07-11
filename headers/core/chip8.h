#ifndef CHIP8_H
#define CHIP8_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SUCCESS 0
#define FAILURE -1

#define MEM_SIZE_B 4096
#define DISPLAY_WIDTH 64
#define DISPLAY_HEIGHT 32
#define BYTES_PER_ROW (DISPLAY_WIDTH / 8)
#define CHIP8_KEY_COUNT 16
#define CHIP8_REGISTER_COUNT 16
#define CHIP8_STACK_DEPTH 16
#define CHIP8_PROGRAM_START 0x200
#define CHIP8_FONT_START 0x50

typedef uint8_t byte_t;
typedef uint16_t mem_addr_t;
typedef uint16_t instruction_t;
typedef uint8_t nibble_t; // Since memory (in the host architecture, not CHIP-8) is byte-addressed, we can't use less than 8 bits
typedef uint8_t bit_t;    // Since memory (in the host architecture, not CHIP-8) is byte-addressed, we can't use less than 8 bits

typedef struct {
    byte_t memory[MEM_SIZE_B];   // Writable RAM memory (4KB)

    // Every byte is a 8 pixels, so display is (DISPLAY_WIDTH/8) x (DISPLAY_HEIGHT) pixels 
    // Every display sprite should be between 1 and 15 bytes tall (no width limitation besides memory size)
    // 0 bits are considered transparent and 1 bits will 'flip' the pixels 
    // in the location of the display that it's drawn to
    byte_t display[DISPLAY_HEIGHT][BYTES_PER_ROW]; // Display screen representation. Updated at 60Hz
    bool display_dirty; // Every time the display is updated we need to set this flag to true so any frontend knows that the display has changed

    // Hexadecimal keypad (original COSMAC VIP behaviour)
    // It has 16 keys, labelled 0 through F 
    // Physically it's arranged in a  4x4 grid
    byte_t keypad[CHIP8_KEY_COUNT]; // 0 = up, 1 = down.  Current state: is key down right now?
    byte_t keypad_prev[CHIP8_KEY_COUNT]; // Previous state: was key down during the previous CPU step?
    bool pressed_key_keyboard; // Have we already seen a key press?
    bool released_key_keyboard; // Have we seen that same key released?
    byte_t key_keyboard; // Which key are we waiting to release?

    byte_t v[CHIP8_REGISTER_COUNT]; // General-purpose value registers. Note: v[0xF] is also used as a flag register (set to 0 or 1)

    mem_addr_t pc;  // Program counter register. Starts at 0x200 by convention
    mem_addr_t idx; // Index register. Used to point at memory addresses

    // Timer registers.
    // As long as their value is above 0, they shoulkd be decremented by one 60 times per second (60 Hz)
    // This is independent of the speed of the fetch/decode/execute loop
    byte_t delay_timer;
    byte_t sound_timer; // Should make a 'beep' as long as it's above 0

    // Usual LIFO data structure
    // Used to call and return from subroutines only
    // Originally in the same physical space as the RAM, but we'll manage it as its own separated memory space
    mem_addr_t stack[CHIP8_STACK_DEPTH];
    int stack_top;
} Chip8;

void chip8_init(Chip8 *chip8);
bool chip8_load_rom(Chip8 *chip8, const byte_t *rom, size_t rom_size);
void chip8_step(Chip8 *chip8);
void chip8_tick_timers(Chip8 *chip8);
void chip8_set_key(Chip8 *chip8, byte_t key, bool is_down);
void chip8_clear_keys(Chip8 *chip8);
const byte_t (*chip8_display(const Chip8 *chip8))[BYTES_PER_ROW];
bool chip8_display_dirty(const Chip8 *chip8);
void chip8_clear_display_dirty(Chip8 *chip8);
bool chip8_sound_enabled(const Chip8 *chip8);

#endif
