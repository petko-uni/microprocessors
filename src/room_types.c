/**
 * @file: room_types.c
 * @desc: Special rooms - treasure, shrine, spike trap and web
 * @auth: James Farrelly (C24402114)
 */

#include <character.h>
#include <colours.h>
#include <display.h>
#include <enemy.h>
#include <fx.h>
#include <infobox.h>
#include <music.h>
#include <nucleo_f031k6/clock.h>
#include <rand.h>
#include <room_types.h>
#include <rooms.h>
#include <status.h>
#include <util.h>

#include <game_config.h>

#define NUM_SPECIAL                                                            \
  (TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS + WEB_ROOMS)
#define NO_ROOM ((room_t)~0u)

/* the floor art is made of 8x8 cells */
#define CELL 8
#define SPIKE_CELLS 3 /* along each side */
#define SPIKE_PITCH 9
#define SPIKE_X 50
#define SPIKE_HIT_X 51 /* the part that hurts */
#define SPIKE_HIT_SIZE 24
#define WEB_CELLS 4
#define WEB_X 47
#define WEB_SIZE (WEB_CELLS * CELL)
#define REPAINT_MS 100u
#define MAX_STEP_MS 200u /* longer gaps (pause) don't count */

typedef enum { SPIKES_DOWN, SPIKES_WARNING, SPIKES_UP } spike_t;

static const uint8_t s_treasure_icon[] = {0x00, 0x18, 0x3c, 0x18,
                                          0x66, 0xff, 0xff, 0x66};
static const uint8_t s_shrine_icon[] = {0x18, 0x7e, 0x7e, 0x18,
                                        0x18, 0x18, 0x7e, 0xff};
static const uint8_t s_web_art[] = {0x81, 0x42, 0x24, 0x18,
                                    0x18, 0x24, 0x42, 0x81};
static const uint8_t s_spike_art[][CELL] = {
    {0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00},  /* holes */
    {0x00, 0x00, 0x00, 0x00, 0x18, 0x3c, 0x00, 0x00},  /* tips */
    {0x10, 0x10, 0x38, 0x38, 0x7c, 0x7c, 0xfe, 0x00}}; /* up */
static const uint16_t s_spike_colours[] = {COLOUR_GRAY, COLOUR_SILVER,
                                           COLOUR_RED};

/* rooms of each type, in the order of room_type_t */
static room_t s_rooms[SPECIAL_ROOM_CAPACITY];
static uint16_t s_cycle_ms = 0;
static uint32_t s_last_ms = 0, s_paint_ms = 0;
static uint8_t s_painted_x, s_painted_y; /* where the player was */
static bool s_spiked = false;            /* already hit by this rise */

static room_type_t s_type_of(uint8_t index) {
  if (index < TREASURE_ROOMS)
    return ROOM_TREASURE;
  if (index < TREASURE_ROOMS + SHRINE_ROOMS)
    return ROOM_SHRINE;
  if (index < TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS)
    return ROOM_SPIKES;
  return ROOM_WEB;
}

room_type_t get_room_type(room_t room) {
  for (uint8_t i = 0; i < NUM_SPECIAL; i++)
    if (s_rooms[i] == room)
      return s_type_of(i);

  return ROOM_NORMAL;
}

void clear_room_types(void) {
  for (uint8_t i = 0; i < NUM_SPECIAL; i++)
    s_rooms[i] = NO_ROOM;
}

/* rewards hide in dead ends; hazards prefer rooms you pass through */
void place_room_types(void) {
  for (uint8_t i = 0; i < NUM_SPECIAL; i++) {
    bool reward = s_type_of(i) <= ROOM_SHRINE;

    for (cfg_u8 tries = 0; tries < ROOM_PLACE_TRIES; tries++) {
      room_t room = random_room();
      if (room == get_player_room() || room_is_taken(room))
        continue;

      s_rooms[i] = room;
      if (is_dead_end(room) == reward)
        break;
    }
  }
}

static spike_t s_spikes(void) {
  if (s_cycle_ms < SPIKE_DOWN_MS)
    return SPIKES_DOWN;
  if (s_cycle_ms < SPIKE_DOWN_MS + SPIKE_WARNING_MS)
    return SPIKES_WARNING;
  return SPIKES_UP;
}

static bool s_player_on(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
  const character *player = get_character();

  return rect_intersects_rect(player->x, player->y, player->width,
                              player->height, x, y, w, h);
}

/*
 * Draws both colours in runs, so nothing flickers, and leaves out runs that
 * someone is standing on.
 */
static void s_paint_cell(uint8_t x, uint8_t y, const uint8_t *rows,
                         uint16_t colour) {
  for (uint8_t row = 0; row < CELL; row++) {
    uint8_t start = 0;

    for (uint8_t i = 1; i <= CELL; i++) {
      bool lit = rows[row] & (0x80 >> start);
      if (i < CELL && (bool)(rows[row] & (0x80 >> i)) == lit)
        continue;

      if (!s_player_on(x + start, y + row, i - start, 1) &&
          !enemy_covers(x + start, y + row, i - start, 1))
        fill_rect(x + start, y + row, i - start, 1,
                  lit ? colour : COLOUR_BLACK);
      start = i;
    }
  }
}

void paint_room_floor(void) {
  room_type_t type = get_room_type(get_player_room());

  s_paint_ms = nucleo_f031k6_millis;
  s_painted_x = get_character()->x;
  s_painted_y = get_character()->y;

  if (type == ROOM_SPIKES) {
    spike_t state = s_spikes();

    for (uint8_t row = 0; row < SPIKE_CELLS; row++)
      for (uint8_t col = 0; col < SPIKE_CELLS; col++)
        s_paint_cell(SPIKE_X + col * SPIKE_PITCH,
                     SPIKE_X + 4 + row * SPIKE_PITCH, s_spike_art[state],
                     s_spike_colours[state]);
  } else if (type == ROOM_WEB) {
    for (uint8_t row = 0; row < WEB_CELLS; row++)
      for (uint8_t col = 0; col < WEB_CELLS; col++)
        s_paint_cell(WEB_X + col * CELL, WEB_X + 4 + row * CELL, s_web_art,
                     COLOUR_GRAY);
  }
}

void draw_room_type_icon(room_type_t type, uint8_t x, uint8_t y) {
  switch (type) {
  case ROOM_TREASURE:
    draw_icon(x, y, s_treasure_icon, COLOUR_GOLD, 1);
    break;
  case ROOM_SHRINE:
    draw_icon(x, y, s_shrine_icon, SHRINE_COLOUR, 1);
    break;
  case ROOM_SPIKES:
    draw_icon(x, y, s_spike_art[SPIKES_UP], COLOUR_RED, 1);
    break;
  case ROOM_WEB:
    draw_icon(x, y, s_web_art, COLOUR_GRAY, 1);
    break;
  default:
    break;
  }
}

void draw_room_feature(void) {
  room_type_t type = get_room_type(get_player_room());

  if (type == ROOM_TREASURE)
    draw_centre_icon(s_treasure_icon, COLOUR_GOLD);
  else if (type == ROOM_SHRINE)
    draw_centre_icon(s_shrine_icon, SHRINE_COLOUR);
}

/* what the floor art has at (x, y), matching what is painted */
uint16_t room_type_colour(uint8_t x, uint8_t y) {
  const uint8_t *art;
  uint16_t colour;
  uint8_t col, row, scale = 1;

  switch (get_room_type(get_player_room())) {
  case ROOM_SHRINE: /* stays while your lives are full */
    art = s_shrine_icon, colour = SHRINE_COLOUR, scale = CENTRE_SCALE;
    col = x - CENTRE_X, row = y - CENTRE_Y;
    break;
  case ROOM_WEB:
    col = x - WEB_X, row = y - (WEB_X + 4);
    if (col >= WEB_SIZE || row >= WEB_SIZE)
      return COLOUR_BLACK;
    art = s_web_art, colour = COLOUR_GRAY;
    col &= CELL - 1, row &= CELL - 1;
    break;
  case ROOM_SPIKES:
    col = x - SPIKE_X, row = y - (SPIKE_X + 4);
    if (col >= SPIKE_CELLS * SPIKE_PITCH || row >= SPIKE_CELLS * SPIKE_PITCH)
      return COLOUR_BLACK;
    art = s_spike_art[s_spikes()], colour = s_spike_colours[s_spikes()];
    col %= SPIKE_PITCH, row %= SPIKE_PITCH;
    break;
  default:
    return COLOUR_BLACK;
  }

  return art_pixel(art, col, row, scale) ? colour : COLOUR_BLACK;
}

void enter_room_type(void) {
  s_cycle_ms = 0; /* spikes always start down as you walk in */
  s_spiked = false;
}

/* treasure and shrines are gone once used */
static void s_use_up(room_t room) {
  for (uint8_t i = 0; i < NUM_SPECIAL; i++)
    if (s_rooms[i] == room)
      s_rooms[i] = NO_ROOM;

  fill_rect(CENTRE_X, CENTRE_Y, CENTRE_SIZE, CENTRE_SIZE, COLOUR_BLACK);
  render_character();
  render_enemies();
  redraw_minimap();
}

static void s_touch_feature(room_t room, room_type_t type) {
  static bool was_on = false;
  bool on = s_player_on(CENTRE_X, CENTRE_Y, CENTRE_SIZE, CENTRE_SIZE);
  bool arrived = on && !was_on;
  was_on = on;

  if (!on)
    return;

  if (type == ROOM_TREASURE) {
    s_use_up(room);
    for (cfg_u8 i = 0; i < TREASURE_COINS; i++)
      inc_infobox_coins();
    streak_coin();
    start_sparkle(CENTRE_X + CENTRE_SIZE / 2, CENTRE_Y + CENTRE_SIZE / 2);
    show_message("+" CONFIG_TEXT(TREASURE_COINS) " coins!", COLOUR_GOLD);
    play_sound_effect(COIN_SOUND_NOTE, COIN_SOUND_MS);
  } else if (gain_life()) {
    s_use_up(room);
    show_message("Healed!", SHRINE_COLOUR);
    play_sound_effect(KEY_SOUND_NOTE, KEY_SOUND_MS);
  } else if (arrived)
    show_message("Full!", COLOUR_WHITE); /* it waits until you need it */
}

void step_room_type(void) {
  uint32_t now = nucleo_f031k6_millis;
  uint32_t elapsed = now - s_last_ms;
  s_last_ms = now;

  room_t room = get_player_room();
  room_type_t type = get_room_type(room);
  if (type == ROOM_NORMAL)
    return;

  if (type == ROOM_TREASURE || type == ROOM_SHRINE) {
    s_touch_feature(room, type);
    return;
  }

  bool changed = false;
  if (type == ROOM_SPIKES && elapsed < MAX_STEP_MS) {
    spike_t before = s_spikes();

    s_cycle_ms += elapsed;
    if (s_cycle_ms >= SPIKE_DOWN_MS + SPIKE_WARNING_MS + SPIKE_UP_MS)
      s_cycle_ms = 0;
    changed = s_spikes() != before;

    if (s_spikes() != SPIKES_UP)
      s_spiked = false;
    else if (!s_spiked && s_player_on(SPIKE_HIT_X, SPIKE_HIT_X + 4,
                                      SPIKE_HIT_SIZE, SPIKE_HIT_SIZE)) {
      s_spiked = true;
      hurt_player();
      changed = true;
    }
  }

  const character *player = get_character();
  if (changed || player->x != s_painted_x || player->y != s_painted_y ||
      now - s_paint_ms >= REPAINT_MS) {
    paint_room_floor();
    render_character(); /* the floor shows through them */
  }
}

cfg_u8 room_move_interval(cfg_u8 base_ms) {
  if (get_room_type(get_player_room()) == ROOM_WEB &&
      s_player_on(WEB_X, WEB_X + 4, WEB_SIZE, WEB_SIZE))
    return base_ms + ((base_ms * WEB_SLOW_EIGHTHS) >> 3);

  return base_ms;
}

uint16_t room_type_map_colour(room_t room, uint16_t otherwise) {
  room_type_t type = get_room_type(room);

  if (type == ROOM_TREASURE)
    return MAP_COIN;
  if (type == ROOM_SHRINE)
    return MAP_SHRINE;

  return otherwise;
}
