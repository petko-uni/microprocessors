/**
 * @file: room_types.h
 * @desc: Special rooms - treasure, shrine, spike trap and web
 * @auth: James Farrelly (C24402114)
 */

#ifndef ROOM_TYPES_H_
#define ROOM_TYPES_H_

#include <stdbool.h>
#include <stdint.h>

#include <config_types.h>

typedef enum room_type {
  ROOM_TREASURE, /* a pile of coins, taken once */
  ROOM_SHRINE,   /* gives back a lost life, once */
  ROOM_SPIKES,   /* spikes rise and fall in the middle */
  ROOM_WEB,      /* slows you in the middle */
  ROOM_NORMAL
} room_type_t;

void clear_room_types(void); /* call before building a floor */
void place_room_types(void); /* after the key and exit, before coins */
room_type_t get_room_type(room_t room);

void enter_room_type(void); /* call after the player changes room */
void step_room_type(void);  /* call every loop while playing */
void paint_room_floor(void);  /* webs and spikes, around whoever is there */
void draw_room_feature(void); /* the treasure or shrine, if any */
uint16_t room_type_colour(uint8_t x, uint8_t y); /* its floor art there */

cfg_u8 room_move_interval(cfg_u8 base_ms); /* the player's ms per pixel */
uint16_t room_type_map_colour(room_t room, uint16_t otherwise);
void draw_room_type_icon(room_type_t type, uint8_t x, uint8_t y); /* 8x8 */

#endif // !ROOM_TYPES_H_
