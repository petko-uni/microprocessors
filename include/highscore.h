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
 * Submit a new score
 * @param score The score to submit (saved only if it beats the best)
 */
void highscore_submit(uint16_t score);

#endif // !HIGHSCORE_H_