#include "sdl/input.h"

static bool sdl_input_scancode_to_keypad_index(SDL_Scancode scancode, byte_t *out_key) {
    switch(scancode) {
    case SDL_SCANCODE_1:
        *out_key = 0x1;
        return true;
    case SDL_SCANCODE_2:
        *out_key = 0x2;
        return true;
    case SDL_SCANCODE_3:
        *out_key = 0x3;
        return true;
    case SDL_SCANCODE_4:
        *out_key = 0xC;
        return true;
    case SDL_SCANCODE_Q:
        *out_key = 0x4;
        return true;
    case SDL_SCANCODE_W:
        *out_key = 0x5;
        return true;
    case SDL_SCANCODE_E:
        *out_key = 0x6;
        return true;
    case SDL_SCANCODE_R:
        *out_key = 0xD;
        return true;
    case SDL_SCANCODE_A:
        *out_key = 0x7;
        return true;
    case SDL_SCANCODE_S:
        *out_key = 0x8;
        return true;
    case SDL_SCANCODE_D:
        *out_key = 0x9;
        return true;
    case SDL_SCANCODE_F:
        *out_key = 0xE;
        return true;
    case SDL_SCANCODE_Z:
        *out_key = 0xA;
        return true;
    case SDL_SCANCODE_X:
        *out_key = 0x0;
        return true;
    case SDL_SCANCODE_C:
        *out_key = 0xB;
        return true;
    case SDL_SCANCODE_V:
        *out_key = 0xF;
        return true;
    default:
        return false;
    }
}

void sdl_input_handle_event(const SDL_Event *event, Chip8 *chip8) {
    switch(event->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
        byte_t chip8_key;
        if(sdl_input_scancode_to_keypad_index(event->key.scancode, &chip8_key)) {
            chip8_set_key(chip8, chip8_key, event->key.down);
        }
        break;
    }
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        chip8_clear_keys(chip8);
        break;
    default:
        break;
    }
}
