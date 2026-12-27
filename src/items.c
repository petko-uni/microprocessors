/**
 * @file: items.c
 * @desc: Pickups and power-ups
 */

#include <character.h>
#include <display.h>
#include <enemy.h>
#include <fx.h>
#include <infobox.h>
#include <items.h>
#include <music.h>
#include <notes.h>
#include <nucleo_f031k6/clock.h>
#include <rand.h>
#include <rooms.h>
#include <status.h>
#include <util.h>
#include <game_config.h>

#define ICON_SIZE 8
#define ITEM_SCALE 2 /* in a room; 1 on the HUD */
#define ITEM_PIXELS (ICON_SIZE * ITEM_SCALE)
#define ITEM_X 52 /* middle of the room */
#define ITEM_Y 56

#define MAX_STEP_MS 200u /* longer gaps (pause) don't use up effects */

/* byte-swapped BGR565 */

/* HUD panel under the floor number, a 2 x 2 grid */
#define HUD_Y 19
#define HUD_PITCH (ICON_SIZE + 1)
#define HUD_W (2 * HUD_PITCH - 1)
#define HUD_H (2 * HUD_PITCH)

static const char *const s_names[] = {"Shield!", "+" CONFIG_TEXT(HOURGLASS_BONUS_S) "s",   "Freeze!",
                                      "Map!",    "Boots!", "Lure!"};

static const uint8_t s_icons[ITEM_NONE][ICON_SIZE] = {
    {0xff, 0xff, 0xdb, 0xc3, 0xdb, 0x7e, 0x3c, 0x18}, /* shield */
    {0xff, 0x42, 0x24, 0x18, 0x18, 0x24, 0x7e, 0xff}, /* hourglass */
    {0x18, 0x99, 0x5a, 0x3c, 0x3c, 0x5a, 0x99, 0x18}, /* snowflake */
    {0x00, 0xff, 0x9f, 0xef, 0xf5, 0xfb, 0xf5,
     0xff}, /* map, X marks the spot */
    {0x38, 0x38, 0x38, 0x38, 0x3c, 0x3f, 0x3f, 0x00},  /* boot */
    {0x0c, 0x18, 0x10, 0x3c, 0x7e, 0xff, 0xff, 0x3c},  /* bait */
    {0x00, 0x7e, 0xff, 0x00, 0xe7, 0xff, 0xff, 0xff}}; /* chest */

CONFIG_TABLE uint16_t s_colours[ITEM_NONE] = {
    SHIELD_COLOUR, HOURGLASS_COLOUR, FREEZE_COLOUR, MAP_ITEM_COLOUR,
    BOOTS_COLOUR,  LURE_COLOUR, CHEST_COLOUR};

CONFIG_TABLE uint8_t s_choices[][ITEM_TABLE_SIZE] = {
    {EASY_ITEM_TABLE}, {MEDIUM_ITEM_TABLE}, {HARD_ITEM_TABLE}};

CONFIG_TABLE uint8_t s_chest[ITEM_TABLE_SIZE] = {CHEST_TABLE};

/* a short list would quietly fill the gaps with shields */
#define CHECK_TABLE(t)                                                         \
  _Static_assert(sizeof((uint8_t[]){t}) == ITEM_TABLE_SIZE,                    \
                 #t " needs ITEM_TABLE_SIZE entries")
CHECK_TABLE(EASY_ITEM_TABLE);
CHECK_TABLE(MEDIUM_ITEM_TABLE);
CHECK_TABLE(HARD_ITEM_TABLE);
CHECK_TABLE(CHEST_TABLE);

static room_t s_room[ITEM_CAPACITY];
static uint8_t s_type[ITEM_CAPACITY];
static bool s_shield = false;
static uint16_t s_freeze_ms, s_boots_ms, s_slow_ms, s_lure_ms;
static room_t s_lure_room;
static uint8_t s_hud_shown;
static uint32_t s_last_ms;

static void s_draw_icon(uint8_t x, uint8_t y, item_t item, uint8_t scale) {
  draw_icon(x, y, s_icons[item], s_colours[item], scale);
}

/* Endless has no timer, so an hourglass would do nothing */
static item_t s_usable(item_t item) {
  if (item == ITEM_HOURGLASS && get_enemy_difficulty() == ENEMY_ENDLESS)
    return ITEM_FREEZE;

  return item;
}

void draw_item_icon(item_t item, uint8_t x, uint8_t y, uint8_t scale) {
  s_draw_icon(x, y, item, scale);
}

void reset_items(void) {
  s_shield = false;
  s_freeze_ms = s_boots_ms = s_slow_ms = s_lure_ms = 0;
  s_last_ms = nucleo_f031k6_millis;
}

item_t item_in_room(room_t room) {
  for (uint8_t i = 0; i < ITEMS_PER_FLOOR; i++)
    if (s_type[i] != ITEM_NONE && s_room[i] == room)
      return (item_t)s_type[i];

  return ITEM_NONE;
}

/* a free room, preferring dead ends so the best finds carry some risk */
static bool s_pick_room(room_t *out) {
  bool found = false;

  for (cfg_u8 i = 0; i < ITEM_PLACE_TRIES; i++) {
    room_t room = random_room();

    if (room == get_player_room() || room_is_taken(room) ||
        item_in_room(room) != ITEM_NONE)
      continue;

    *out = room;
    found = true;
    if (is_dead_end(room))
      break;
  }

  return found;
}

void place_floor_items(void) {
  uint8_t level = get_enemy_level();
  uint8_t count = level == ENEMY_HARD ? HARD_ITEMS_PER_FLOOR : ITEMS_PER_FLOOR;

  s_lure_ms = 0; /* its room belonged to the old floor */

  for (uint8_t i = 0; i < ITEMS_PER_FLOOR; i++)
    s_type[i] = ITEM_NONE;

  for (uint8_t i = 0; i < count; i++)
    if (s_pick_room(&s_room[i]))
      s_type[i] = s_usable((item_t)s_choices[level][sys_rand(0, ITEM_TABLE_SIZE)]);
}

void draw_room_item(void) {
  item_t item = item_in_room(get_player_room());

  if (item != ITEM_NONE)
    s_draw_icon(ITEM_X, ITEM_Y, item, ITEM_SCALE);
}

static bool s_showing(uint16_t remaining) {
  return remaining > EFFECT_WARNING_MS || (remaining >> EFFECT_FLICKER_SHIFT) & 1;
}

static uint8_t s_hud_state(void) {
  return (s_shield ? 1 : 0) | (s_showing(s_freeze_ms) ? 2 : 0) |
         (s_showing(s_boots_ms) ? 4 : 0) | (s_showing(s_slow_ms) ? 8 : 0) |
         (s_showing(s_lure_ms) ? 16 : 0);
}

void draw_item_hud(void) {
  s_hud_shown = s_hud_state();
  fill_rect(0, HUD_Y, HUD_W, HUD_H, COLOUR_BLACK);

  if (s_hud_shown & 1)
    s_draw_icon(0, HUD_Y, ITEM_SHIELD, 1);
  if (s_hud_shown & 2)
    s_draw_icon(HUD_PITCH, HUD_Y, ITEM_FREEZE, 1);
  if (s_hud_shown & 4)
    s_draw_icon(0, HUD_Y + HUD_PITCH, ITEM_BOOTS, 1);
  if (s_hud_shown & 8) /* slowed: a red boot in the same place */
    draw_icon(0, HUD_Y + HUD_PITCH, s_icons[ITEM_BOOTS], COLOUR_RED, 1);
  if (s_hud_shown & 16)
    s_draw_icon(HUD_PITCH, HUD_Y + HUD_PITCH, ITEM_LURE, 1);
}

static void s_apply(item_t item) {
  if (item < ITEM_CHEST)
    show_message(s_names[item], s_colours[item]);

  switch (item) {
  case ITEM_SHIELD:
    s_shield = true;
    break;
  case ITEM_HOURGLASS:
    add_infobox_time(HOURGLASS_BONUS_S);
    break;
  case ITEM_FREEZE:
    s_freeze_ms = FREEZE_MS;
    break;
  case ITEM_MAP:
    reveal_map();
    break;
  case ITEM_BOOTS:
    s_boots_ms = BOOTS_MS;
    s_slow_ms = 0;
    break;
  case ITEM_LURE:
    s_lure_ms = LURE_MS;
    s_lure_room = get_player_room();
    break;
  default:
    break;
  }
}

static void s_collect(item_t item) {
  bool bad = false;

  for (uint8_t i = 0; i < ITEMS_PER_FLOOR; i++)
    if (s_room[i] == get_player_room())
      s_type[i] = ITEM_NONE;

  fill_rect(ITEM_X, ITEM_Y, ITEM_PIXELS, ITEM_PIXELS, COLOUR_BLACK);

  if (item == ITEM_CHEST) {
    uint8_t result = s_chest[sys_rand(0, ITEM_TABLE_SIZE)];

    if (result == CHEST_SLOW) {
      bad = true;
      s_slow_ms = SLOW_MS;
      s_boots_ms = 0;
      show_message("Slowed!", COLOUR_RED);
    } else if (result == CHEST_PENALTY) {
      bad = true;
      penalise_infobox(CHEST_PENALTY_S);
      show_message(get_enemy_difficulty() == ENEMY_ENDLESS ? "-1 coin" : "-" CONFIG_TEXT(CHEST_PENALTY_S) "s",
                   COLOUR_RED);
    } else
      s_apply(s_usable((item_t)result));
  } else
    s_apply(item);

  if (!bad)
    start_sparkle(ITEM_X + ITEM_PIXELS / 2, ITEM_Y + ITEM_PIXELS / 2);
  render_character();
  render_enemies();
  redraw_minimap();
  play_sound_effect(bad ? BAD_ITEM_SOUND_NOTE : GOOD_ITEM_SOUND_NOTE, ITEM_SOUND_MS);
}

static void s_count_down(uint16_t *remaining, uint16_t elapsed) {
  *remaining = *remaining > elapsed ? *remaining - elapsed : 0;
}

void step_items(void) {
  uint32_t now = nucleo_f031k6_millis;
  uint32_t elapsed = now - s_last_ms;
  s_last_ms = now;

  if (elapsed < MAX_STEP_MS) {
    s_count_down(&s_freeze_ms, elapsed);
    s_count_down(&s_boots_ms, elapsed);
    s_count_down(&s_slow_ms, elapsed);
    s_count_down(&s_lure_ms, elapsed);
  }

  item_t item = item_in_room(get_player_room());
  const character *player = get_character();

  if (item != ITEM_NONE &&
      rect_intersects_rect(player->x, player->y, player->width, player->height,
                           ITEM_X, ITEM_Y, ITEM_PIXELS, ITEM_PIXELS))
    s_collect(item);

  if (s_hud_state() != s_hud_shown)
    draw_item_hud();
}

bool use_shield(void) {
  if (!s_shield)
    return false;

  s_shield = false;
  return true;
}

bool enemies_frozen(void) { return s_freeze_ms != 0; }

bool freeze_tint(void) { return s_showing(s_freeze_ms); }

bool lure_active(room_t *room) {
  *room = s_lure_room;
  return s_lure_ms != 0;
}

cfg_u8 item_move_interval(cfg_u8 base_ms) {
  if (s_boots_ms)
    return (base_ms * BOOTS_INTERVAL_EIGHTHS) >> 3;
  if (s_slow_ms)
    return base_ms + ((base_ms * SLOW_EXTRA_EIGHTHS) >> 3);

  return base_ms;
}