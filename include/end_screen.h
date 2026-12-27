/**
 * @file: include/end_screen.h
 * @desc: End screen interface - displays win/lose screen
 * @auth: James Farrelly (C24402114)
 */

#ifndef END_SCREEN_H_
#define END_SCREEN_H_

#include <stdbool.h>

/**
 * Draws the end screen based on whether the player won or lost
 * @param won: true if the player won, false if the player lost
 */
void draw_end_screen(bool won);

/**
 * Steps the end screen logic, should be called every loop while it is showing
 */
void step_end_screen(void); /* call every loop while it is showing */

#endif // END_SCREEN_H_