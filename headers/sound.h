#ifndef SOUND_H
#define SOUND_H

#include <stdbool.h>

bool sound_init(void);
void sound_shutdown(void);
void sound_set_enabled(bool enabled);

#endif
