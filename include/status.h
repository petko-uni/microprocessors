#ifndef STATUS_H_
#define STATUS_H_

#include <config_types.h>
#include <stdbool.h>
#include <stdint.h>

#include <game_config.h> /* IWYU pragma: export: MAX_LIVES */

void reset_status(void); /* new game */
void step_status(void);  /* message and streak timers */

cfg_u8 get_lives(void);
uint8_t get_lives_lost(void);  /* this game */
uint8_t get_best_streak(void); /* most coins chained this game */
uint16_t get_start_best(void); /* Endless high score when this game began */
void lose_life(void);
bool gain_life(void); /* false if already full */
void draw_lives(void);
void streak_coin(void); /* call for every coin collected */

/* shows text over the infobox for a moment */
void show_message(const char *text, uint16_t colour);
void clear_message(void);
bool message_showing(void);

/* 8x8 one-bit picture, each pixel drawn as a scale x scale square */
void draw_icon(uint8_t x, uint8_t y, const uint8_t *rows, uint16_t colour,
               uint8_t scale);

#endif // STATUS_H_