#ifndef ITEMS_H_
#define ITEMS_H_

#include <stdbool.h>
#include <stdint.h>

#include <config_types.h>

typedef enum item {
  ITEM_SHIELD,
  ITEM_HOURGLASS,
  ITEM_FREEZE,
  ITEM_MAP,
  ITEM_BOOTS,
  ITEM_LURE,
  ITEM_CHEST,
  ITEM_NONE
} item_t;

void reset_items(void);       /* new game: drops all effects */
void place_floor_items(void); /* call after generating a floor */
item_t item_in_room(room_t room);
void draw_item_icon(item_t item, uint8_t x, uint8_t y, uint8_t scale);
void draw_room_item(void); /* the item in the player's room, if any */
void draw_item_hud(void);  /* active effects, top left */
void step_items(void);     /* pickups and timers: call while playing */

bool use_shield(void); /* true if it absorbed a hit */
bool enemies_frozen(void);
bool freeze_tint(void);          /* flickers just before the freeze ends */
bool lure_active(room_t *room); /* room is set when true */
cfg_u8 item_move_interval(cfg_u8 base_ms); /* the player's ms per pixel */

#endif // ITEMS_H_