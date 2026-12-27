/**
 * @file: config_types.h
 * @desc: Types for values that settings limit. One byte on the board; wider
 *        for the desktop god mode, so it can go past the board's limits.
 */

#ifndef CONFIG_TYPES_H_
#define CONFIG_TYPES_H_

#include <stdint.h>

#ifndef GOD_MODE
typedef uint8_t cfg_u8;    /* a count or time that a setting fills */
typedef uint8_t room_t;    /* a room id: (row << ROOM_SHIFT) | column */
typedef uint8_t map_row_t; /* one bit per room in a row */
#define ROOM_SHIFT 3
#else
typedef uint16_t cfg_u8;
typedef uint16_t room_t;
typedef uint32_t map_row_t;
#define ROOM_SHIFT 5
#endif

#endif // !CONFIG_TYPES_H_
