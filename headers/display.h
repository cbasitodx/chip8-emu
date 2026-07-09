#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdbool.h>

#include "architecture.h"

bool display_init(void);
void display_shutdown(void);
bool display_process_events(void);
bool display_render(const byte_t disp[DISPLAY_HEIGHT][BYTES_PER_ROW]);

#endif
