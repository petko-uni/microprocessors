#ifndef HELP_SCREEN_H_
#define HELP_SCREEN_H_

#include <io.h>

void draw_help_screen(void);

/* call every loop while it is showing: up and down pick, right plays */
void step_help_screen(const input_status *const input);

#endif // HELP_SCREEN_H_