/**
 * @file: rooms.h
 * @desc: Room system interface - maze floors, collision and coins
 * @auth: James Farrelly (C24402114)
 */

#ifndef ROOMS_H_
#define ROOMS_H_

#include <stdbool.h>
#include <stdint.h>

#include <config_types.h>

#include "character.h"

/* sides, ordered so that the opposite of s is 3 - s */
#define SIDE_TOP 0
#define SIDE_LEFT 1
#define SIDE_RIGHT 2
#define SIDE_BOTTOM 3
#define SIDE_COUNT 4
#define OPPOSITE(side) (SIDE_COUNT - 1 - (side))

/* where the key, exit and other features sit */
#define CENTRE_X 52
#define CENTRE_Y 56
#define CENTRE_SIZE 16
#define CENTRE_SCALE 2

/* A room id is (row << ROOM_SHIFT) | column */
room_t get_player_room(void);
room_t pick_far_room(void); /* a random room well away from the player */

/*
 * The next room on the shortest route. side is set to the door used to leave.
 * from and to must be different rooms.
 */
room_t next_room_towards(room_t from, room_t to, uint8_t *side);

uint8_t get_floor(void);
room_t random_room(void);
bool is_dead_end(room_t room);   /* only one way in */
bool room_is_taken(room_t room); /* holds something: coin, key, exit... */
void reveal_map(void);    /* the map item */
bool has_map(void);       /* found on this floor */
bool take_map_request(void); /* true once, just after it is picked up */
void draw_full_map(void); /* fills the game window */
bool has_key(void);
void draw_objective_icon(uint8_t x, uint8_t y,
                         bool exit_stairs); /* 8x8 key or stairs */
void redraw_minimap(void);

void init_rooms(void);   /* new game: generates the first floor */
void step_rooms(void);   /* coin pickup and moving between rooms */
void animate_room(void); /* call every loop while playing */
void render_current_room(void);
bool colliding_with_walls(const character *const player);

void set_coin_generation_chance(uint8_t percentage);
void redraw_coin(void);

/* what is on the floor of this room at a pixel: black, or some of its art */
uint16_t floor_colour(uint8_t x, uint8_t y);

/* whether an 8x8 picture drawn at scale 1 or 2 is lit, x and y from its corner */
bool art_pixel(const uint8_t *rows, uint8_t x, uint8_t y, uint8_t scale);
void draw_centre_icon(const uint8_t *rows, uint16_t colour); /* 8x8, doubled */
void remove_coin(void);

#endif // !ROOMS_H_