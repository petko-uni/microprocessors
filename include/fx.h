/**
 * @file: fx.h
 * @desc: Visual effects for coins and sparkles
 * @author: James Farrelly (C24402114)
 */

#ifndef FX_H_
#define FX_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * Draw the coin at the given coordinates with its current spin frame
 * @param cx The x-coordinate of the coin's center
 * @param cy The y-coordinate of the coin's center
 */
void draw_coin(uint8_t cx, uint8_t cy);  /* current spin frame */

/**
 * Step the coin's animation for the current game step
 * @param cx The x-coordinate of the coin's center
 * @param cy The y-coordinate of the coin's center
 * @return True if the coin has been redrawn, false otherwise
 */
bool step_coin(uint8_t cx, uint8_t cy);  /* true when it has been redrawn */

/**
 * Start a sparkle effect at the given coordinates
 * @param cx The x-coordinate of the sparkle's center
 * @param cy The y-coordinate of the sparkle's center
 */
void start_sparkle(uint8_t cx, uint8_t cy);

/**
 * Step the sparkle effect for the current game step
 * @return True if the sparkle has been redrawn, false otherwise
 */
bool step_sparkle(void);

/**
 * Stop the sparkle effect
 */
void stop_sparkle(void);

#endif // FX_H_