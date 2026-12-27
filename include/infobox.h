/**
 * @file: infobox.h
 * @desc: Information box (HUD) interface - displays coins and timer
 * @auth: James Farrelly (C24402114)
 */

#ifndef INFOBOX_H_
#define INFOBOX_H_

#include <config_types.h>
#include <stdint.h>
#include <stdbool.h>

#define RUNNING_STATUS_RUN  (0x0) /* The game is running. */
#define RUNNING_STATUS_WIN  (0x1) /* The game has been won. */
#define RUNNING_STATUS_LOSS (0x2) /* The game has been lost. */
#define RUNNING_STATUS_QUIT (0x3) /* The player gave up. */

/**
 * Initialize the information box (HUD) display
 */
void init_infobox(void);

/**
 * Submit the current score for endless mode
 */
void submit_endless_score(void);

/**
 * Penalise the infobox (e.g., for enemy collision)
 * @param seconds Number of seconds to penalise the timer by
 */
void penalise_infobox(cfg_u8 seconds);

/**
 * Resume the infobox after being paused
 */
void resume_infobox(void);

/**
 * Update infobox display and timer countdown
 */
void step_infobox(void);

/**
 * Renders the infobox now
 */
void render_infobox(void);

/**
 * Set the target number of coins to collect
 * @param coins Target coin count
 */
void set_infobox_coins(cfg_u8 coins);

/**
 * Increment the current coin count by one
 */
void inc_infobox_coins(void);

/**
 * Get the current coin count
 * @return Current coin count
 */
uint16_t get_infobox_coins(void);

/**
 * Set the starting time for the countdown timer
 * @param time Starting time in seconds
 */
void set_infobox_start_time(uint16_t time);

/**
 * Add time to the infobox countdown timer
 * @param seconds Number of seconds to add
 */
void add_infobox_time(cfg_u8 seconds);

/**
 * Gets the running status of the game.
 */
uint8_t get_running_status(void);

#endif // !INFOBOX_H_
