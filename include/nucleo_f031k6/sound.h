/**
 * @file: nucleo_f031k6/sound.h
 * @desc: PWM-based sound generation interface
 * @auth: James Farrelly (C24402114)
 */

#ifndef NUCLEO_F031K6_SOUND_H_
#define NUCLEO_F031K6_SOUND_H_

#include <stdint.h>

#include <stm32f031x6.h>

/**
 * Initializes sound.
 */
void init_nucleo_f031k6_sound(void);

/**
 * Sets what should be sounding from now on. Each pitch is in Hz, 0 for silent.
 * The board has one buzzer, so it plays the effect if there is one, otherwise
 * the drum, otherwise the melody. The desktop and web versions play all three.
 *
 * @param melody The tune's pitch.
 * @param level How faded the tune is: 0 is full, 1 and 2 are quieter.
 * @param drum The percussion's pitch.
 * @param effect The sound effect's pitch.
 */
void play_nucleo_f031k6_sound(uint16_t melody, uint8_t level, uint16_t drum,
                              uint16_t effect);

#endif
