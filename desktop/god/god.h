/**
 * @file: desktop/god/god.h
 * @desc: God mode - a cheat and tweak menu for the computer version
 * @auth: James Farrelly (C24402114)
 */

#ifndef GOD_H_
#define GOD_H_

#include <SDL.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* menu.c */
void god_menu(SDL_Window *window, SDL_Renderer *renderer); /* until closed */
bool god_used(void);  /* opened during this run */
void god_new_run(void);
void god_apply(void); /* copy changed settings into the game's tables */
void god_load_overrides(void); /* read overrides.cfg, once, at startup */
#ifdef __EMSCRIPTEN__
void god_save_settings(void);  /* keep what has been changed, in the browser */
bool god_settings_saved(void); /* whether anything has been */
#endif
const char *god_text(const char *text); /* fills in "{SETTING}" */
size_t god_strlen(const char *text);
void god_print_text(const char *text, size_t len, uint8_t scale, uint8_t x,
                    uint8_t y, uint16_t colour, uint16_t bg);

/* cheats that stay on */
extern bool god_invincible, god_freeze_enemies, god_freeze_time;

/* the wrappers of each game source */
bool god_can_open(void);           /* playing, not in a menu */
void god_redraw(uint32_t paused_ms);
uint32_t desktop_ticks(void);      /* the game's clock (platform.c) */

void god_new_floor(void);          /* rebuild this floor */
void god_next_floor(void);
void god_set_floor(int floor);
int god_column(void);
int god_row(void);
void god_teleport(int column, int row);
bool god_wall_open(int side);
void god_set_wall(int side, bool open);
bool god_coin_here(void);
void god_set_coin(bool coin);
void god_key_here(void);
void god_exit_here(void);
void god_give_key(void);

int god_room_type(void);
bool god_set_room_type(int type);  /* false if that type has none to place */

void god_give_item(int item);
void god_place_item(int item);     /* in this room */
void god_remove_items(void);
int god_table_get(int table, int slot); /* table 3 is the chest */
void god_table_set(int table, int slot, int item);
void god_apply_items(void);

int god_enemy_count(void);         /* how many this difficulty allows */
void god_set_enemy_count(int count);
void god_spawn_enemy(bool here);
void god_remove_enemy(void);
void god_apply_enemies(void);

void god_apply_modes(void);

int god_coins(void);
void god_set_coins(int coins);
int god_time(void);
void god_set_time(int seconds);
void god_set_lives(int lives);

#endif // !GOD_H_
