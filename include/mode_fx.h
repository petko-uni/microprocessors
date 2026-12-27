/**
 * @file: mode_fx.h
 * @desc: Animations on the mode select screen
 * @auth: James Farrelly (C24402114)
 */

#ifndef MODE_FX_H_
#define MODE_FX_H_

#include <stdint.h>

/* options in the mode select menu, in order */
#define MODE_FX_EASY 0
#define MODE_FX_MEDIUM 1
#define MODE_FX_HARD 2
#define MODE_FX_ENDLESS 3
#define MODE_FX_RANDOM 4
#define MODE_FX_RETURN 5

#define MODE_FX_SCENE_Y 140 /* the strip under the description */

/* start the scene for an option, in the strip under its description */
void draw_mode_scene(uint8_t mode);

/* call every loop: moves the scene and the embers beside the list */
void step_mode_fx(uint16_t ember_colour);

#endif
