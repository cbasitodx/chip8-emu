#include "core/chip8.h"

#include <string.h>

#include "core/cpu.h"

static const byte_t fontset[CHIP8_KEY_COUNT * 5] = {      // Built-in font. Each font character is 4px wide by 5px tall
                                                          // size is 16 x 5 because we have 16 characters of 5 bytes each 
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

static void chip8_save_keypad_state(Chip8 *chip8) {
    memcpy(chip8->keypad_prev, chip8->keypad, sizeof(chip8->keypad));
}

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

void chip8_init(Chip8 *chip8) {
    memset(chip8, 0, sizeof(*chip8));
    chip8->pc = CHIP8_PROGRAM_START;
    chip8->stack_top = -1;

    // Memory initialization
    // Load the font in memory in the range 0x50-0x9F by popular convention
    for (size_t i = 0; i < sizeof(fontset); i++) {
        chip8->memory[CHIP8_FONT_START + i] = fontset[i];
    }
}

bool chip8_load_rom(Chip8 *chip8, const byte_t *rom, size_t rom_size) {
    if(rom == NULL || rom_size > MEM_SIZE_B - CHIP8_PROGRAM_START) {
        return false;
    }

    // Load the ROM in memory
    memcpy(chip8->memory + CHIP8_PROGRAM_START, rom, rom_size);
    return true;
}

void chip8_step(Chip8 *chip8) {
    // Fetch the instruction to be executed and update the PC
    instruction_t instruction_to_be_executed_raw = fetch(chip8);

    // Create an Instruction struct for the decode and execute phase
    Instruction instruction_to_be_executed = (Instruction){0};
    instruction_to_be_executed.instruction_raw = instruction_to_be_executed_raw;

    // Decode & Execute (grouped for simplicity)
    decode_and_execute(chip8, &instruction_to_be_executed);
    chip8_save_keypad_state(chip8);
}

void chip8_tick_timers(Chip8 *chip8) {
    // Update timers
    if(chip8->delay_timer > 0) chip8->delay_timer -= 1;
    if(chip8->sound_timer > 0) chip8->sound_timer -= 1;
}

void chip8_set_key(Chip8 *chip8, byte_t key, bool is_down) {
    if(key >= CHIP8_KEY_COUNT) {
        return;
    }

    chip8->keypad[key] = is_down ? 1 : 0;
}

void chip8_clear_keys(Chip8 *chip8) {
    memset(chip8->keypad, 0, sizeof(chip8->keypad));
}

const byte_t (*chip8_display(const Chip8 *chip8))[BYTES_PER_ROW] {
    return chip8->display;
}

bool chip8_display_dirty(const Chip8 *chip8) {
    return chip8->display_dirty;
}

void chip8_clear_display_dirty(Chip8 *chip8) {
    chip8->display_dirty = false;
}

bool chip8_sound_enabled(const Chip8 *chip8) {
    return chip8->sound_timer > 0;
}
