#ifndef ENEMY_H_
#define ENEMY_H_

#include <stdbool.h>
#include <stdint.h>

#include <config_types.h>

#define ENEMY_W 10
#define ENEMY_H 12

typedef enum enemy_difficulty {
  ENEMY_EASY,
  ENEMY_MEDIUM,
  ENEMY_HARD,
  ENEMY_ENDLESS /* ramps up each floor, to MAX_ENEMIES of them */
} enemy_difficulty_t;

void set_enemy_difficulty(
    enemy_difficulty_t difficulty); /* when a mode is picked */
enemy_difficulty_t get_enemy_difficulty(void);
uint8_t get_enemy_level(void); /* ENEMY_EASY to ENEMY_HARD, even in Endless */
void reset_enemies(void);      /* new game or floor: they respawn later */
void enter_room_enemies(void); /* call after the player changes room */
void render_enemies(void);
void hurt_player(void); /* a hit: a shield blocks it, else it costs a life */
bool enemy_covers(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void step_enemies(void);
void step_hit_effect(void); /* call every loop */
bool enemy_in_room(room_t room);
void resume_enemies(uint32_t paused_ms); /* a pause costs them no time */

/* Draws one shadow figure; look_x and look_y (0 or 1) shift its eyes */
void draw_shadow(uint8_t x, uint8_t y, bool ambusher, uint8_t look_x,
                 uint8_t look_y);

#endif // ENEMY_H_