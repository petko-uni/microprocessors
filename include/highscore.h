/**
 * @file: highscore.h
 * @desc: Highscore management interface
 * @author: James Farrelly (C24402114)
 */

#ifndef HIGHSCORE_H_
#define HIGHSCORE_H_

#include <stdint.h>

/**
 * Get the current highscore
 * @return The current highscore
 */
uint16_t highscore_get(void);

/**
 * The deepest floor reached in Endless, or 0 if none yet
 */
uint16_t highscore_floor(void);

/**
 * Submit an Endless run
 * @param score Coins collected (saved if it beats the best)
 * @param floor Floor reached (saved if it beats the best)
 */
void highscore_submit(uint16_t score, uint16_t floor);

#endif // !HIGHSCORE_H_