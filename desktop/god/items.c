/* src/items.c, plus giving and placing items */
#include <items.h>

/* callers elsewhere get the versions below, which can cheat */
#define use_shield shipped_use_shield
#define enemies_frozen shipped_enemies_frozen
#define place_floor_items shipped_place_floor_items

/* used by s_colours, which is filled in from the settings later */
#undef SHIELD_COLOUR
#undef HOURGLASS_COLOUR
#undef FREEZE_COLOUR
#undef MAP_ITEM_COLOUR
#undef BOOTS_COLOUR
#undef LURE_COLOUR
#undef CHEST_COLOUR
#define SHIELD_COLOUR GODDEF_SHIELD_COLOUR
#define HOURGLASS_COLOUR GODDEF_HOURGLASS_COLOUR
#define FREEZE_COLOUR GODDEF_FREEZE_COLOUR
#define MAP_ITEM_COLOUR GODDEF_MAP_ITEM_COLOUR
#define BOOTS_COLOUR GODDEF_BOOTS_COLOUR
#define LURE_COLOUR GODDEF_LURE_COLOUR
#define CHEST_COLOUR GODDEF_CHEST_COLOUR

#include <items.c>

#undef use_shield
#undef enemies_frozen
#undef place_floor_items

#include <god.h>

bool use_shield(void) { return god_invincible || shipped_use_shield(); }

bool enemies_frozen(void) {
  return god_freeze_enemies || shipped_enemies_frozen();
}

void god_remove_items(void) {
  for (uint8_t i = 0; i < ITEM_CAPACITY; i++)
    s_type[i] = ITEM_NONE;
}

void place_floor_items(void) {
  god_remove_items(); /* slots past ITEMS_PER_FLOOR too */
  shipped_place_floor_items();
}

void god_give_item(int item) {
  if (item == ITEM_CHEST)
    s_collect(ITEM_CHEST);
  else
    s_apply((item_t)item);
}

void god_place_item(int item) {
  int slot = -1;

  for (int i = 0; i < ITEMS_PER_FLOOR; i++)
    if (s_type[i] == ITEM_NONE || s_room[i] == get_player_room()) {
      slot = i;
      if (s_type[i] != ITEM_NONE)
        break;
    }

  if (slot < 0) /* all in use: allow one more */
    slot = ITEMS_PER_FLOOR < ITEM_CAPACITY ? ITEMS_PER_FLOOR++ : 0;

  s_type[slot] = item;
  s_room[slot] = get_player_room();
}

static uint8_t *s_entry(int table, int slot) {
  return table < 3 ? &s_choices[table][slot] : &s_chest[slot];
}

int god_table_get(int table, int slot) { return *s_entry(table, slot); }

void god_table_set(int table, int slot, int item) {
  *s_entry(table, slot) = item;
}

void god_apply_items(void) {
  static const int ids[ITEM_NONE] = {
      GOD_SHIELD_COLOUR, GOD_HOURGLASS_COLOUR, GOD_FREEZE_COLOUR,
      GOD_MAP_ITEM_COLOUR, GOD_BOOTS_COLOUR, GOD_LURE_COLOUR,
      GOD_CHEST_COLOUR};

  for (int i = 0; i < ITEM_NONE; i++)
    s_colours[i] = god_value[ids[i]];
}
