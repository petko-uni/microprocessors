/**
 * @file backdrop.h
 * @brief Functions for drawing and animating backdrop elements like bricks and torches.
 * @author James Farrelly (C24402114)
 */

#ifndef BACKDROP_H_
#define BACKDROP_H_

#include <stdint.h>

#define NO_TORCH 0 /* as right_x: draw only the left torch */

/**
 * Draw a brick pattern at the specified position and size.
 *
 * @param x The x-coordinate of the top-left corner.
 * @param y The y-coordinate of the top-left corner.
 * @param w The width of the brick area.
 * @param h The height of the brick area.
 */
void draw_bricks(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/**
 * Draw torches at the specified positions and animate them.
 * @param left_x The x-coordinate of the left torch.
 * @param right_x The x-coordinate of the right torch.
 * @param y The y-coordinate of the torches.
 */
void draw_torches(uint8_t left_x, uint8_t right_x, uint8_t y);

/**
 * Animate the torches. Should be called every loop while the torches are on screen.
 * @brief Step the torches animation.
 */
void step_torches(void); /* call every loop while the torches are on screen */

#endif // BACKDROP_H_