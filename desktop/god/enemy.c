/* src/enemy.c, plus spawning and removing */
/* used by s_levels, which is filled in from the settings later */
#undef EASY_ENEMY_COUNT
#define EASY_ENEMY_COUNT GODDEF_EASY_ENEMY_COUNT
#undef EASY_ENEMY_MOVE_MS
#define EASY_ENEMY_MOVE_MS GODDEF_EASY_ENEMY_MOVE_MS
#undef EASY_ENEMY_PENALTY_S
#define EASY_ENEMY_PENALTY_S GODDEF_EASY_ENEMY_PENALTY_S
#undef EASY_ENEMY_WAIT_MS
#define EASY_ENEMY_WAIT_MS GODDEF_EASY_ENEMY_WAIT_MS
#undef EASY_ENEMY_HOP_MS
#define EASY_ENEMY_HOP_MS GODDEF_EASY_ENEMY_HOP_MS
#undef EASY_ENEMY_RESPAWN_MS
#define EASY_ENEMY_RESPAWN_MS GODDEF_EASY_ENEMY_RESPAWN_MS
#undef MEDIUM_ENEMY_COUNT
#define MEDIUM_ENEMY_COUNT GODDEF_MEDIUM_ENEMY_COUNT
#undef MEDIUM_ENEMY_MOVE_MS
#define MEDIUM_ENEMY_MOVE_MS GODDEF_MEDIUM_ENEMY_MOVE_MS
#undef MEDIUM_ENEMY_PENALTY_S
#define MEDIUM_ENEMY_PENALTY_S GODDEF_MEDIUM_ENEMY_PENALTY_S
#undef MEDIUM_ENEMY_WAIT_MS
#define MEDIUM_ENEMY_WAIT_MS GODDEF_MEDIUM_ENEMY_WAIT_MS
#undef MEDIUM_ENEMY_HOP_MS
#define MEDIUM_ENEMY_HOP_MS GODDEF_MEDIUM_ENEMY_HOP_MS
#undef MEDIUM_ENEMY_RESPAWN_MS
#define MEDIUM_ENEMY_RESPAWN_MS GODDEF_MEDIUM_ENEMY_RESPAWN_MS
#undef HARD_ENEMY_COUNT
#define HARD_ENEMY_COUNT GODDEF_HARD_ENEMY_COUNT
#undef HARD_ENEMY_MOVE_MS
#define HARD_ENEMY_MOVE_MS GODDEF_HARD_ENEMY_MOVE_MS
#undef HARD_ENEMY_PENALTY_S
#define HARD_ENEMY_PENALTY_S GODDEF_HARD_ENEMY_PENALTY_S
#undef HARD_ENEMY_WAIT_MS
#define HARD_ENEMY_WAIT_MS GODDEF_HARD_ENEMY_WAIT_MS
#undef HARD_ENEMY_HOP_MS
#define HARD_ENEMY_HOP_MS GODDEF_HARD_ENEMY_HOP_MS
#undef HARD_ENEMY_RESPAWN_MS
#define HARD_ENEMY_RESPAWN_MS GODDEF_HARD_ENEMY_RESPAWN_MS

#include <enemy.c>

#include <god.h>

#undef EASY_ENEMY_COUNT
#define EASY_ENEMY_COUNT (god_value[GOD_EASY_ENEMY_COUNT])
#undef EASY_ENEMY_MOVE_MS
#define EASY_ENEMY_MOVE_MS (god_value[GOD_EASY_ENEMY_MOVE_MS])
#undef EASY_ENEMY_PENALTY_S
#define EASY_ENEMY_PENALTY_S (god_value[GOD_EASY_ENEMY_PENALTY_S])
#undef EASY_ENEMY_WAIT_MS
#define EASY_ENEMY_WAIT_MS (god_value[GOD_EASY_ENEMY_WAIT_MS])
#undef EASY_ENEMY_HOP_MS
#define EASY_ENEMY_HOP_MS (god_value[GOD_EASY_ENEMY_HOP_MS])
#undef EASY_ENEMY_RESPAWN_MS
#define EASY_ENEMY_RESPAWN_MS (god_value[GOD_EASY_ENEMY_RESPAWN_MS])
#undef MEDIUM_ENEMY_COUNT
#define MEDIUM_ENEMY_COUNT (god_value[GOD_MEDIUM_ENEMY_COUNT])
#undef MEDIUM_ENEMY_MOVE_MS
#define MEDIUM_ENEMY_MOVE_MS (god_value[GOD_MEDIUM_ENEMY_MOVE_MS])
#undef MEDIUM_ENEMY_PENALTY_S
#define MEDIUM_ENEMY_PENALTY_S (god_value[GOD_MEDIUM_ENEMY_PENALTY_S])
#undef MEDIUM_ENEMY_WAIT_MS
#define MEDIUM_ENEMY_WAIT_MS (god_value[GOD_MEDIUM_ENEMY_WAIT_MS])
#undef MEDIUM_ENEMY_HOP_MS
#define MEDIUM_ENEMY_HOP_MS (god_value[GOD_MEDIUM_ENEMY_HOP_MS])
#undef MEDIUM_ENEMY_RESPAWN_MS
#define MEDIUM_ENEMY_RESPAWN_MS (god_value[GOD_MEDIUM_ENEMY_RESPAWN_MS])
#undef HARD_ENEMY_COUNT
#define HARD_ENEMY_COUNT (god_value[GOD_HARD_ENEMY_COUNT])
#undef HARD_ENEMY_MOVE_MS
#define HARD_ENEMY_MOVE_MS (god_value[GOD_HARD_ENEMY_MOVE_MS])
#undef HARD_ENEMY_PENALTY_S
#define HARD_ENEMY_PENALTY_S (god_value[GOD_HARD_ENEMY_PENALTY_S])
#undef HARD_ENEMY_WAIT_MS
#define HARD_ENEMY_WAIT_MS (god_value[GOD_HARD_ENEMY_WAIT_MS])
#undef HARD_ENEMY_HOP_MS
#define HARD_ENEMY_HOP_MS (god_value[GOD_HARD_ENEMY_HOP_MS])
#undef HARD_ENEMY_RESPAWN_MS
#define HARD_ENEMY_RESPAWN_MS (god_value[GOD_HARD_ENEMY_RESPAWN_MS])

static int s_endless_override = -1; /* -1: by floor, as normal */

int god_endless_count(int normal) {
  return s_endless_override < 0 ? normal : s_endless_override;
}

void god_apply_enemies(void) {
  const level_t levels[] = {
      {EASY_ENEMY_COUNT, EASY_ENEMY_MOVE_MS, EASY_ENEMY_PENALTY_S, EASY_ENEMY_WAIT_MS, EASY_ENEMY_HOP_MS, EASY_ENEMY_RESPAWN_MS},
      {MEDIUM_ENEMY_COUNT, MEDIUM_ENEMY_MOVE_MS, MEDIUM_ENEMY_PENALTY_S, MEDIUM_ENEMY_WAIT_MS, MEDIUM_ENEMY_HOP_MS, MEDIUM_ENEMY_RESPAWN_MS},
      {HARD_ENEMY_COUNT, HARD_ENEMY_MOVE_MS, HARD_ENEMY_PENALTY_S, HARD_ENEMY_WAIT_MS, HARD_ENEMY_HOP_MS, HARD_ENEMY_RESPAWN_MS}};

  for (int i = 0; i < 3; i++)
    s_levels[i] = levels[i];

  for (int i = MAX_ENEMIES; i < ENEMY_CAPACITY; i++)
    s_enemies[i].active = false;
}

int god_enemy_count(void) { return s_level()->count; }

void god_set_enemy_count(int count) {
  count = count < 0 ? 0 : count > MAX_ENEMIES ? MAX_ENEMIES : count;

  if (s_difficulty == ENEMY_ENDLESS)
    s_endless_override = count;
  else /* into the setting, so it stays */
    god_value[s_difficulty == ENEMY_EASY     ? GOD_EASY_ENEMY_COUNT
              : s_difficulty == ENEMY_MEDIUM ? GOD_MEDIUM_ENEMY_COUNT
                                             : GOD_HARD_ENEMY_COUNT] = count;
  god_apply_enemies();

  for (int i = count; i < ENEMY_CAPACITY; i++)
    s_enemies[i].active = false;
}

/* one more than are about now, straight away */
void god_spawn_enemy(bool here) {
  int i = 0;
  while (i < MAX_ENEMIES && s_enemies[i].active)
    i++;
  if (i >= MAX_ENEMIES)
    return;

  if (god_enemy_count() <= i)
    god_set_enemy_count(i + 1);

  enemy_t *e = &s_enemies[i];
  e->active = true;

  if (here) {
    e->room = get_player_room();
    s_appear(e, s_start_pos[START_SPOT(i)][0], s_start_pos[START_SPOT(i)][1], NO_DOOR);
  } else {
    e->on_screen = false;
    e->room = pick_far_room();
    e->next_ms = nucleo_f031k6_millis + s_level()->hop_ms;
  }
}

/* and it stays gone, as one fewer is allowed */
void god_remove_enemy(void) {
  int count = god_enemy_count();
  if (count)
    god_set_enemy_count(count - 1);
}
