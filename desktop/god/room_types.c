/* src/room_types.c, plus changing what a room is */
#include <room_types.c>

#include <god.h>

int god_room_type(void) { return get_room_type(get_player_room()); }

bool god_set_room_type(int type) {
  uint8_t room = get_player_room();
  int slot = -1;

  for (int i = 0; i < NUM_SPECIAL; i++) {
    if (s_rooms[i] == room)
      s_rooms[i] = NO_ROOM;
    /* prefer a spare slot of that type over moving one already placed */
    if ((int)s_type_of(i) == type && (slot < 0 || s_rooms[i] == NO_ROOM))
      slot = i;
  }

  if (slot >= 0)
    s_rooms[slot] = room;

  return slot >= 0 || type == ROOM_NORMAL;
}
