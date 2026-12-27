/* src/rooms.c, plus god mode's map editing */
#include <rooms.h>

#define init_rooms shipped_init_rooms
#include <rooms.c>
#undef init_rooms

#include <god.h>

void init_rooms(void) {
  god_new_run(); /* earlier cheating no longer counts */
  shipped_init_rooms();
}

int god_column(void) { return s_x; }
int god_row(void) { return s_y; }

static void s_keep_inside(void) {
  if (s_x >= MAP_SIZE)
    s_x = MAP_SIZE - 1;
  if (s_y >= MAP_SIZE)
    s_y = MAP_SIZE - 1;
}

void god_new_floor(void) {
  s_keep_inside();
  s_generate_floor();
  reset_enemies();
}

void god_next_floor(void) {
  if (s_floor < UINT8_MAX)
    s_floor++;
  god_new_floor();
}

void god_set_floor(int floor) {
  s_floor = floor < 1 ? 1 : floor > UINT8_MAX ? UINT8_MAX : floor;
}

void god_teleport(int column, int row) {
  s_x = column, s_y = row;
  s_keep_inside();
  s_visited[s_y] |= BIT(s_x);
  enter_room_type();
  enter_room_enemies();
}

bool god_wall_open(int side) { return s_is_open(side); }

/* a door belongs to two rooms; one bit holds both */
void god_set_wall(int side, bool open) {
  uint8_t x = s_x + (side == SIDE_RIGHT), y = s_y + (side == SIDE_BOTTOM);

  if (x >= MAP_SIZE || y >= MAP_SIZE || (side == SIDE_TOP && !y) ||
      (side == SIDE_LEFT && !x))
    return; /* the edge of the floor */

  map_row_t *bits = side == SIDE_TOP || side == SIDE_BOTTOM ? &s_open_north[y]
                                                          : &s_open_west[y];
  *bits = open ? *bits | BIT(x) : *bits & ~BIT(x);
}

bool god_coin_here(void) { return s_has_coin(); }

void god_set_coin(bool coin) {
  s_coins[s_y] = coin ? s_coins[s_y] | BIT(s_x) : s_coins[s_y] & ~BIT(s_x);
}

void god_key_here(void) {
  s_key_room = get_player_room();
  s_has_key = false;
}

void god_exit_here(void) { s_exit_room = get_player_room(); }

void god_give_key(void) { s_has_key = true; }
