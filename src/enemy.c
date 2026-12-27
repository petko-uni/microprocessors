/**
 * @file: enemy.c
 * @desc: Enemies - hunters that follow the player through the maze
 */

#include <stdbool.h>

#include <character.h>
#include <display.h>
#include <enemy.h>
#include <infobox.h>
#include <items.h>
#include <music.h>
#include <notes.h>
#include <nucleo_f031k6/clock.h>
#include <rooms.h>
#include <st7735s.h>
#include <status.h>
#include <util.h>
#include <game_config.h>

/* change these two to set how many enemies there can be, and of which kind */

/* the last ones are ambushers, so levels with few enemies get rushers */
#define IS_AMBUSHER(e) ((e) - s_enemies >= MAX_ENEMIES - NUM_AMBUSHERS)
#define ROOM_PIXELS (3 * 42) /* three 42 px tiles */
#define ENEMY_MAX_X (ROOM_PIXELS - ENEMY_W)
#define ENEMY_MAX_Y (ROOM_PIXELS - ENEMY_H)

#define LEN_OF(a) (sizeof(a) / sizeof((a)[0]))
#define DOOR_GAP 2 /* from the edge when coming through a door */
#define NO_DOOR SIDE_COUNT

#define EYE_W 2
#define EYE_H 1
#define EYE_LEFT_X 2
#define EYE_RIGHT_X 5
#define EYE_Y 3
#define TAIL_ROWS 2 /* rows that waver at the bottom */
#define BODY_ROWS (ENEMY_H - TAIL_ROWS)

#define FLASH_PHASES (FLASH_COUNT * 2)

typedef struct level {
  cfg_u8 count;        /* enemies alive at once */
  cfg_u8 move_ms;      /* time per pixel: lower is faster */
  cfg_u8 penalty_s;    /* seconds lost when hit */
  uint16_t wait_ms;    /* warning time before they move */
  uint16_t hop_ms;     /* time to cross a room you aren't in */
  uint16_t respawn_ms; /* time before one appears again */
} level_t;

CONFIG_TABLE level_t s_levels[] = {
    {EASY_ENEMY_COUNT, EASY_ENEMY_MOVE_MS, EASY_ENEMY_PENALTY_S,
     EASY_ENEMY_WAIT_MS, EASY_ENEMY_HOP_MS, EASY_ENEMY_RESPAWN_MS},
    {MEDIUM_ENEMY_COUNT, MEDIUM_ENEMY_MOVE_MS, MEDIUM_ENEMY_PENALTY_S,
     MEDIUM_ENEMY_WAIT_MS, MEDIUM_ENEMY_HOP_MS, MEDIUM_ENEMY_RESPAWN_MS},
    {HARD_ENEMY_COUNT, HARD_ENEMY_MOVE_MS, HARD_ENEMY_PENALTY_S,
     HARD_ENEMY_WAIT_MS, HARD_ENEMY_HOP_MS, HARD_ENEMY_RESPAWN_MS}};

/* top left corner of an enemy standing in each doorway */
static const uint8_t s_door_pos[SIDE_COUNT][2] = {
    {(ROOM_PIXELS - ENEMY_W) / 2, DOOR_GAP},
    {DOOR_GAP, (ROOM_PIXELS - ENEMY_H) / 2},
    {ENEMY_MAX_X - DOOR_GAP, (ROOM_PIXELS - ENEMY_H) / 2},
    {(ROOM_PIXELS - ENEMY_W) / 2, ENEMY_MAX_Y - DOOR_GAP}};

/* where each one stands if already in the room you enter: a 3x3 grid in the
 * middle */
static const uint8_t s_start_pos[][2] = {{46, 46}, {72, 72}, {72, 46},
                                         {46, 72}, {59, 59}, {59, 46},
                                         {59, 72}, {46, 59}, {72, 59}};

_Static_assert(ENEMY_CAPACITY >= 1 &&
                   START_SPOT(ENEMY_CAPACITY - 1) < LEN_OF(s_start_pos),
               "MAX_ENEMIES must be 1 to 9");

typedef struct enemy {
  character body;
  uint32_t next_ms;
  room_t room;
  uint8_t door; /* door: the one it came through, if it walked in */
  bool active, on_screen, spawning, visible, x_first;
} enemy_t;

/* 'E' is the glowing edge, anything else is black */
static const char s_body[BODY_ROWS][ENEMY_W + 1] = {
    "...EEEE...", "..EBBBBE..", ".EBBBBBBE.", ".EBBBBBBE.", ".EBBBBBBE.",
    "..EBBBBE..", ".EBBBBBBE.", "EBBBBBBBBE", "EBEBBBBEBE", "E.EBBBBE.E"};

static const char s_tail[2][TAIL_ROWS][ENEMY_W + 1] = {
    {".EBBEEBBE.", ".E.E..E.E."}, {".EBEBBEBE.", "E..E..E..E"}};

static enemy_t s_enemies[ENEMY_CAPACITY];
static enemy_difficulty_t s_difficulty = ENEMY_EASY;
static uint8_t s_last_x, s_last_y; /* player position, for the ambusher */
static int8_t s_head_x, s_head_y;  /* which way the player is going */

static uint32_t s_hit_ms = 0;
static uint32_t s_moved_ms;        /* when the player last moved */
static uint8_t s_moved_x, s_moved_y;
static bool s_befriended, s_lucky; /* once each per floor */
static bool s_flashing = false, s_inverted = false;

uint8_t get_enemy_level(void) {
  if (s_difficulty != ENEMY_ENDLESS)
    return s_difficulty;

  uint8_t level = get_floor() - 1; /* a level harder on each new floor */
  return level > ENEMY_HARD ? ENEMY_HARD : level;
}

/*
 * Endless ignores the difficulty table: every floor adds an enemy, up to
 * MAX_ENEMIES, and makes them a bit quicker and more punishing.
 */
static const level_t *s_endless_level(void) {
  static level_t level;

  uint8_t floors = get_floor() - 1;
  uint8_t step = floors < ENDLESS_RAMP_FLOORS ? floors : ENDLESS_RAMP_FLOORS;

  level.count =
      ENDLESS_COUNT(floors < MAX_ENEMIES ? floors + 1 : MAX_ENEMIES);
  level.move_ms = ENDLESS_BASE_MOVE_MS - ENDLESS_STEP_MOVE_MS * step;
  level.penalty_s = ENDLESS_BASE_PENALTY_S + ENDLESS_STEP_PENALTY_S * step;
  level.wait_ms = ENDLESS_BASE_WAIT_MS - ENDLESS_STEP_WAIT_MS * step;
  level.hop_ms = ENDLESS_BASE_HOP_MS - ENDLESS_STEP_HOP_MS * step;
  level.respawn_ms = ENDLESS_BASE_RESPAWN_MS - ENDLESS_STEP_RESPAWN_MS * step;

  return &level;
}

static const level_t *s_level(void) {
  if (s_difficulty == ENEMY_ENDLESS)
    return s_endless_level();

  return &s_levels[s_difficulty];
}

enemy_difficulty_t get_enemy_difficulty(void) { return s_difficulty; }

void set_enemy_difficulty(enemy_difficulty_t difficulty) {
  s_difficulty = difficulty;
}

void reset_enemies(void) {
  s_befriended = s_lucky = false;
  for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
    s_enemies[i].active = false;
    s_enemies[i].next_ms = nucleo_f031k6_millis + s_level()->respawn_ms;
  }
}

void resume_enemies(uint32_t paused_ms) {
  s_moved_ms += paused_ms;
  for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    s_enemies[i].next_ms += paused_ms;
}

bool enemy_in_room(room_t room) {
  for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    if (s_enemies[i].active && s_enemies[i].room == room)
      return true;

  return false;
}

/* Flash the screen by toggling the display's colour inversion (no redraw) */
void step_hit_effect(void) {
  if (!s_flashing)
    return;

  uint32_t phase = (nucleo_f031k6_millis - s_hit_ms) >> FLASH_PHASE_SHIFT;
  bool invert = phase < FLASH_PHASES && !(phase & 1);

  if (invert != s_inverted) {
    s_inverted = invert;
    st7735s_cmd(invert ? ST7735S_CMD_INVON : ST7735S_CMD_INVOFF, 0, 0);
  }

  if (phase >= FLASH_PHASES)
    s_flashing = false;
}

static void s_erase(const enemy_t *e) {
  fill_rect(e->body.x, e->body.y, ENEMY_W, ENEMY_H, COLOUR_BLACK);
}

/* One row, drawn as runs of the same colour to keep SPI traffic down */
static void s_draw_row(uint8_t x, uint8_t y, const char *row, uint16_t edge) {
  uint8_t start = 0;

  for (uint8_t i = 1; i <= ENEMY_W; i++) {
    if (i < ENEMY_W && (row[i] == 'E') == (row[start] == 'E'))
      continue;

    fill_rect(x + start, y, i - start, 1,
              row[start] == 'E' ? edge : SHADOW_COLOUR);
    start = i;
  }
}

static void s_draw_figure(uint8_t x, uint8_t y, uint16_t edge, uint8_t look_x,
                          uint8_t look_y) {
  uint8_t wave = (nucleo_f031k6_millis >> WAVER_SPEED_SHIFT) & 1;

  for (uint8_t row = 0; row < BODY_ROWS; row++)
    s_draw_row(x, y + row, s_body[row], edge);
  for (uint8_t row = 0; row < TAIL_ROWS; row++)
    s_draw_row(x, y + BODY_ROWS + row, s_tail[wave][row], edge);

  fill_rect(x + EYE_LEFT_X + look_x, y + EYE_Y + look_y, EYE_W, EYE_H,
            EYE_COLOUR);
  fill_rect(x + EYE_RIGHT_X + look_x, y + EYE_Y + look_y, EYE_W, EYE_H,
            EYE_COLOUR);
}

void draw_shadow(uint8_t x, uint8_t y, bool ambusher, uint8_t look_x,
                 uint8_t look_y) {
  s_draw_figure(x, y, ambusher ? AMBUSHER_EDGE : CHASER_EDGE, look_x, look_y);
}

/* the first shadow leads every BOSS_FLOOR_EVERY-th floor of Endless */
static bool s_is_boss(const enemy_t *e) {
  return BOSS_FLOOR_EVERY && e == s_enemies && s_difficulty == ENEMY_ENDLESS &&
         get_floor() % (BOSS_FLOOR_EVERY ? BOSS_FLOOR_EVERY : 1) == 0;
}

static void s_render(const enemy_t *e) {
  if (!e->active || !e->on_screen || !e->visible)
    return;

  const character *player = get_character();

  /* eyes follow the player */
  uint16_t edge = IS_AMBUSHER(e) ? AMBUSHER_EDGE : CHASER_EDGE;
  if (s_lucky)
    edge = COLOUR_PINK;
  if (s_is_boss(e))
    edge = BOSS_EDGE;
  if (freeze_tint())
    edge = FROZEN_EDGE;

  s_draw_figure(e->body.x, e->body.y, edge, player->x > e->body.x,
                player->y > e->body.y);
}

void render_enemies(void) {
  for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    s_render(&s_enemies[i]);
}

static bool s_hits(const character *a, const character *b) {
  return rect_intersects_rect(a->x, a->y, a->width, a->height, b->x, b->y,
                              b->width, b->height);
}

/* Move one pixel along one axis, if that gets closer and nothing is there */
static bool s_try_step(enemy_t *e, bool x_axis, uint8_t tx, uint8_t ty) {
  character next = e->body;
  uint8_t *pos = x_axis ? &next.x : &next.y;
  uint8_t target = x_axis ? tx : ty;
  uint8_t max = x_axis ? ENEMY_MAX_X : ENEMY_MAX_Y;

  if (*pos < target && *pos < max)
    (*pos)++;
  else if (*pos > target)
    (*pos)--;
  else
    return false;

  if (colliding_with_walls(&next))
    return false;

  for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    if (ENEMIES_BLOCK && &s_enemies[i] != e && s_enemies[i].active && s_enemies[i].on_screen &&
        s_hits(&next, &s_enemies[i].body))
      return false;

  /* clear only the strip left behind: the redraw covers the rest (no flicker)
   */
  if (x_axis)
    fill_rect(next.x > e->body.x ? e->body.x : next.x + ENEMY_W, e->body.y, 1,
              ENEMY_H, COLOUR_BLACK);
  else
    fill_rect(e->body.x, next.y > e->body.y ? e->body.y : next.y + ENEMY_H,
              ENEMY_W, 1, COLOUR_BLACK);

  e->body = next;
  return true;
}

static bool s_move_towards(enemy_t *e, uint8_t tx, uint8_t ty) {
  e->x_first = !e->x_first; /* alternate axes so it closes in diagonally */
  return s_try_step(e, e->x_first, tx, ty) ||
         s_try_step(e, !e->x_first, tx, ty);
}

static uint8_t s_ahead(uint8_t pos, int8_t heading, uint8_t max) {
  int16_t target = pos + heading * AMBUSH_LEAD;

  if (target < 0)
    return 0;
  return target > max ? max : target;
}

static void s_move(enemy_t *e, const character *player) {
  uint8_t tx = player->x, ty = player->y;

  if (IS_AMBUSHER(e)) {
    if (player->x != s_last_x || player->y != s_last_y) {
      s_head_x = (player->x > s_last_x) - (player->x < s_last_x);
      s_head_y = (player->y > s_last_y) - (player->y < s_last_y);
      s_last_x = player->x;
      s_last_y = player->y;
    }

    int16_t dx = player->x - e->body.x, dy = player->y - e->body.y;
    if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) > AMBUSH_CLOSE) {
      tx = s_ahead(tx, s_head_x, ENEMY_MAX_X);
      ty = s_ahead(ty, s_head_y, ENEMY_MAX_Y);
    }
  }

  /* if the ambush point can't be reached, head for the player instead */
  if (s_move_towards(e, tx, ty) || s_move_towards(e, player->x, player->y)) {
    redraw_coin(); /* in case we just erased part of it */
    render_enemies();
  }
}

void hurt_player(void) {
  if (use_shield()) {
    redraw_coin();
    render_character();
    render_enemies();
    redraw_minimap();
    show_message("Blocked!", COLOUR_WHITE);
    play_sound_effect(SHIELD_SOUND_NOTE, HIT_SOUND_MS);
    return;
  }

  s_hit_ms = nucleo_f031k6_millis;
  s_flashing = true;
  remove_coin(); /* the room's coin is lost */
  redraw_coin();
  render_character();
  render_enemies();
  redraw_minimap();
  penalise_infobox(s_level()->penalty_s);
  lose_life();
  show_message("Ouch!", COLOUR_RED);
  play_sound_effect(HIT_SOUND_NOTE, HIT_SOUND_MS);
}

bool enemy_covers(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
  for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
    const enemy_t *e = &s_enemies[i];
    if (e->active && e->on_screen && e->visible &&
        rect_intersects_rect(e->body.x, e->body.y, ENEMY_W, ENEMY_H, x, y, w,
                             h))
      return true;
  }

  return false;
}

static void s_hit_player(enemy_t *e) {
  e->active = false;
  e->next_ms = nucleo_f031k6_millis + s_level()->respawn_ms;
  s_erase(e);

  /* stand quite still and one of them turns out to be friendly */
  if (!s_befriended && nucleo_f031k6_millis - s_moved_ms >= FRIEND_STILL_MS) {
    s_befriended = true;
    inc_infobox_coins();
    show_message("Friend!", COLOUR_PINK);
    play_sound_effect(KEY_SOUND_NOTE, KEY_SOUND_MS);
    redraw_coin();
    render_character();
    return;
  }

  uint8_t lives = get_lives();
  hurt_player();
  if (s_is_boss(e) && get_lives() < lives) /* not if a shield blocked it */
    lose_life();
}

/* Bring an enemy into the player's room, blinking until it is ready */
static void s_appear(enemy_t *e, uint8_t x, uint8_t y, uint8_t door) {
  e->body.width = ENEMY_W;
  e->body.height = ENEMY_H;
  e->body.x = x;
  e->body.y = y;
  e->door = door;
  e->on_screen = e->spawning = e->visible = true;
  e->next_ms = nucleo_f031k6_millis + s_level()->wait_ms;
  s_render(e);
  if (s_is_boss(e))
    show_message("BOSS!", COLOUR_RED);
}

void enter_room_enemies(void) {
  const character *player = get_character();
  room_t here = get_player_room();

  s_last_x = player->x;
  s_last_y = player->y;
  s_head_x = s_head_y = 0;

  for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
    enemy_t *e = &s_enemies[i];
    if (!e->active)
      continue;

    if (e->room == here) {
      s_appear(e, s_start_pos[START_SPOT(i)][0], s_start_pos[START_SPOT(i)][1], NO_DOOR);
    } else if (e->on_screen) {
      /* left behind: it has to walk to the door before it can follow */
      uint8_t side;
      next_room_towards(e->room, here, &side);

      int16_t dx = e->body.x - s_door_pos[side][0];
      int16_t dy = e->body.y - s_door_pos[side][1];
      uint16_t distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);

      e->on_screen = false;
      e->next_ms = nucleo_f031k6_millis + distance * s_level()->move_ms +
                   s_level()->wait_ms;
    }
  }
}

/*
 * Two enemies may follow each other through one door, but never come at the
 * player from two sides, which would leave no way out.
 */
static bool s_can_walk_in(const enemy_t *e, uint8_t door) {
  character spot = {.x = s_door_pos[door][0],
                    .y = s_door_pos[door][1],
                    .width = ENEMY_W,
                    .height = ENEMY_H};

  for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
    const enemy_t *other = &s_enemies[i];
    if (other == e || !other->active || !other->on_screen)
      continue;

    if (other->door != door || s_hits(&spot, &other->body))
      return false;
  }

  return true;
}

/* Spawning and travelling through rooms the player can't see */
static void s_step_away(enemy_t *e, uint8_t index) {
  uint32_t now = nucleo_f031k6_millis;
  if (index >= s_level()->count || (int32_t)(now - e->next_ms) < 0)
    return;
  e->next_ms = now + (s_level()->hop_ms >> s_is_boss(e)); /* a boss: twice */

  if (!e->active) {
    e->active = true;
    e->on_screen = false;
    e->room = pick_far_room();
  } else {
    uint8_t side;
    room_t target;
    if (!lure_active(&target))
      target = get_player_room();
    if (e->room == target)
      return; /* waiting at the bait */

    room_t next = next_room_towards(e->room, target, &side);

    if (next == get_player_room()) {
      uint8_t door = OPPOSITE(side);
      if (!s_can_walk_in(e, door))
        return; /* wait next door */

      e->room = next;
      s_appear(e, s_door_pos[door][0], s_door_pos[door][1], door);
    } else
      e->room = next;
  }

  redraw_minimap();
}

void step_enemies(void) {
  const character *player = get_character();
  uint32_t now = nucleo_f031k6_millis;

  if (player->x != s_moved_x || player->y != s_moved_y) {
    s_moved_x = player->x, s_moved_y = player->y;
    s_moved_ms = now;
  }

  if (!s_lucky && s_difficulty == ENEMY_ENDLESS &&
      get_infobox_coins() == LUCKY_COINS) {
    s_lucky = true;
    show_message("Lucky!", COLOUR_PINK);
    render_enemies();
  }

  if (enemies_frozen()) {
    /* no moving or hitting: just redraw now and then to animate the tint */
    static uint8_t last_phase = 0;
    uint8_t phase = (now >> WAVER_SPEED_SHIFT) & 1;

    if (phase != last_phase) {
      last_phase = phase;
      for (uint8_t i = 0; i < MAX_ENEMIES; i++)
        s_enemies[i].visible = true;
      render_enemies();
    }
    return;
  }

  for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
    enemy_t *e = &s_enemies[i];

    if (!e->active || !e->on_screen) {
      s_step_away(e, i);
      continue;
    }

    bool waiting = (int32_t)(now - e->next_ms) < 0;

    if (e->spawning) {
      /* blinking and harmless until the warning time is up */
      bool visible = !waiting || ((now >> SPAWN_BLINK_SHIFT) & 1);

      if (visible != e->visible) {
        e->visible = visible;
        if (visible)
          s_render(e);
        else {
          s_erase(e);
          redraw_coin();
        }
      }

      if (waiting)
        continue;
      e->spawning = false;
    }

    if (s_hits(player, &e->body)) {
      s_hit_player(e);
      continue;
    }

    if (waiting)
      continue;
    e->next_ms = now + s_level()->move_ms;
    s_move(e, player);
  }
}