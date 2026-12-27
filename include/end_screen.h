/**
 * @file: include/end_screen.h
 * @desc: End screen interface - displays win/lose screen
 * @auth: James Farrelly (C24402114)
 */

#ifndef END_SCREEN_H_
#define END_SCREEN_H_

#include <stdbool.h>

#include <io.h>

/**
 * Draws the end screen based on whether the player won, lost or gave up
 * @param won: true if the player won, false otherwise
 * @param quit: true if the player quit from the pause menu
 */
void draw_end_screen(bool won, bool quit);

/* what the player picked */
typedef enum {
  END_NOTHING, /* still choosing */
  END_RESTART, /* the same mode again, after losing */
  END_NEXT,    /* the next difficulty, after winning Easy or Medium */
  END_HOME
} end_choice_t;

/**
 * Animates the end screen and handles its options
 */
end_choice_t step_end_screen(const input_status *const input); /* every loop */

#endif // END_SCREEN_H_