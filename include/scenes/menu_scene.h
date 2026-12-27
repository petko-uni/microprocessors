/**
 * @file: scenes/menu_scene.h
 * @desc: Menu scene interface - home menu and mode selection
 * @auth: James Farrelly (C24402114)
 */

#ifndef SCENES_MENU_SCENE_H_
#define SCENES_MENU_SCENE_H_

#include <stdint.h>

#include <scenes/scene.h>

/**
 * Get the menu scene instance
 */
SCENE_GET_DEC(menu);

/**
 * Set the coins, time, enemies and music for a mode (MODE_FX_EASY etc.),
 * ready for the game scene to start
 */
void set_up_mode(uint8_t mode);

/* the mode that was last set up */
uint8_t get_mode(void);

/* a mode's name, in its own lettering and colour */
void draw_mode_name(uint8_t mode, uint8_t x, uint8_t y);
uint8_t mode_name_length(uint8_t mode);

#endif // !SCENES_MENU_SCENE_H_