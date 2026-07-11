#ifndef SDL_SOUND_H
#define SDL_SOUND_H

#include <stdbool.h>

bool sdl_sound_init(void);
void sdl_sound_shutdown(void);
void sdl_sound_set_enabled(bool enabled);

#endif
