/*
 * @file: font5x7.h
 * @desc: Character size and text styles
 *        The glyphs, by Pascal Stang (2001), are in src/font_main.inc
 */

#ifndef FONT5X7_H_
#define FONT5X7_H_

#include <stdint.h>

#define FONT_WIDTH 5
#define FONT_HEIGHT 7

/* text styles, which can be added together */
#define TEXT_PLAIN 0
#define TEXT_BOLD 1     /* strokes smeared a column to the right */
#define TEXT_TWO_TONE 2 /* bottom half in a darker shade */
#define TEXT_SLANT 4    /* top half a pixel to the right */
#define TEXT_DIGITS 8   /* the digits from src/font_digits.inc */
#define TEXT_HEAVY 16   /* the thick face from src/font_heavy.inc */

#endif
