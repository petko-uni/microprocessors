/**
 * @file: rooms.c
 * @desc: Room system implementation - each floor is a fixed maze of rooms
 * @auth: James Farrelly (C24402114)
 */

#include <nucleo_f031k6/clock.h>

#include <music.h>
#include <music_tracks.h>
#include <notes.h>

#include <backdrop.h>
#include <fx.h>

#include <character.h>
#include <colours.h>
#include <display.h>
#include <enemy.h>
#include <font5x7.h>
#include <images_data.h>
#include <infobox.h>
#include <items.h>
#include <rand.h>
#include <room_types.h>
#include <rooms.h>
#include <scenes.h>
#include <status.h>
#include <util.h>
#include <game_config.h>

/* floor layout */
#define MAP_START (MAP_SIZE / 2)

#define ROOM_STRIDE (1 << ROOM_SHIFT)
#define ROOM_ID(x, y) (room_t)(((y) << ROOM_SHIFT) | (x))
#define ROOM_COL(id) ((id) & (ROOM_STRIDE - 1))
#define ROOM_ROW(id) ((id) >> ROOM_SHIFT)

/* a room is a 3x3 grid of tiles */
#define TILE 42
#define ROOM_TILES 3
#define ROOM_PIXELS (ROOM_TILES * TILE)

#define COIN_R 8
#define COIN_X ((SCREEN_W / 2) - (COIN_R / 2))
#define COIN_Y ((SCREEN_H / 2) - (COIN_R * 2))

#define ROOM_TORCH_LEFT_X 17
#define ROOM_TORCH_RIGHT_X 104
#define ROOM_TORCH_Y 22 /* below the minimap */
/* a big minimap reaches down into the right torch, which is then left out */
#define ROOM_TORCH_HIT (MAP_FITS && MAP_PANEL > ROOM_TORCH_Y)

/* minimap, on the top right wall */
#define MAP_CELL 2
#define MAP_PITCH (MAP_CELL + 1)
#define MAP_PIXELS (MAP_SIZE * MAP_PITCH - 1)
#define MAP_PAD 2 /* 1 px black gap, then 1 px border */
#define MAP_PANEL (MAP_PIXELS + 2 * MAP_PAD)
#define MAP_X (ROOM_PIXELS - MAP_PANEL - 1 + MAP_PAD)
#define MAP_Y MAP_PAD
/* the panel stays within the top right wall, or isn't drawn */
#define MAP_FITS (MAP_X - MAP_PAD >= ROOM_PIXELS - TILE)

/* full screen map: a square per room, with hallways between them */
#define VIEW_CELL (SCREEN_W / MAP_SIZE)
#define VIEW_OFFSET ((SCREEN_W - VIEW_CELL * MAP_SIZE) / 2)
#define VIEW_MARGIN (VIEW_CELL / 5)
#define VIEW_ROOM (VIEW_CELL - 2 * VIEW_MARGIN)
#define VIEW_HALL (VIEW_CELL / 4)
#define VIEW_HALL_INSET ((VIEW_ROOM - VIEW_HALL) / 2)
#define VIEW_COIN_R 3
#define ICON_PIXELS 8

/* the exit and key sit in the middle of their rooms */
#define KEY_HUD_X 97 /* bottom right wall */
#define KEY_HUD_Y 97
#define BANNER_X 23
#define BANNER_NUMBER_X 95
#define BANNER_Y 56

#define BIT(n) (map_row_t)(1u << (n))

typedef struct area {
  uint8_t x, y, w, h;
} area_t;

static const area_t s_corners[] = {{0, 0, TILE, TILE},
                                   {2 * TILE, 0, TILE, TILE},
                                   {0, 2 * TILE, TILE, TILE},
                                   {2 * TILE, 2 * TILE, TILE, TILE}};

/* indexed by side: the arm, which is a wall when that side is closed */
static const area_t s_arms[SIDE_COUNT] = {{TILE, 0, TILE, TILE},
                                          {0, TILE, TILE, TILE},
                                          {2 * TILE, TILE, TILE, TILE},
                                          {TILE, 2 * TILE, TILE, TILE}};

/* indexed by side: the line that takes you to the next room */
static const area_t s_doors[SIDE_COUNT] = {{TILE, 0, TILE, 1},
                                           {0, TILE, 1, TILE},
                                           {ROOM_PIXELS, TILE, 1, TILE},
                                           {TILE, ROOM_PIXELS, TILE, 1}};

/* one bit per room, one byte per row */
static map_row_t s_open_north[MAP_CAPACITY];
static map_row_t s_open_west[MAP_CAPACITY];
static map_row_t s_coins[MAP_CAPACITY];
static map_row_t s_visited[MAP_CAPACITY];

static uint8_t s_x, s_y; /* current room */
static uint8_t s_floor = 1;
static uint8_t s_coin_chance = 0;
static room_t s_exit_room, s_key_room;
static bool s_has_key = false;
static bool s_has_map = false, s_map_wanted = false; /* this floor's */

static const uint8_t s_player_icon[] = {0x18, 0x3c, 0x18, 0x7e,
                                        0xbd, 0x3c, 0x24, 0x66};
static const uint8_t s_enemy_icon[] = {0x3c, 0x7e, 0xff, 0xff,
                                       0xff, 0xff, 0xff, 0xaa};
static const uint8_t s_key_icon[] = {0x38, 0x44, 0x44, 0x38,
                                     0x10, 0x18, 0x10, 0x18};
static const uint8_t s_locked_icon[] = {0xff, 0xa5, 0xa5, 0xff,
                                        0xa5, 0xa5, 0xff, 0xff};
static const uint8_t s_stairs_icon[] = {0xc0, 0xc0, 0xf0, 0xf0,
                                        0xfc, 0xfc, 0xff, 0xff};

static bool s_is_open_at(uint8_t x, uint8_t y, uint8_t side) {
  switch (side) {
  case SIDE_TOP:
    return s_open_north[y] & BIT(x);
  case SIDE_LEFT:
    return s_open_west[y] & BIT(x);
  case SIDE_RIGHT:
    return x + 1 < MAP_SIZE && (s_open_west[y] & BIT(x + 1));
  default:
    return y + 1 < MAP_SIZE && (s_open_north[y + 1] & BIT(x));
  }
}

static bool s_is_open(uint8_t side) { return s_is_open_at(s_x, s_y, side); }

/* one wall on each floor has something behind it */
static room_t s_secret_room;
static uint8_t s_secret_side;
static uint32_t s_lean_ms;

room_t get_player_room(void) { return ROOM_ID(s_x, s_y); }

uint8_t get_floor(void) { return s_floor; }

room_t pick_far_room(void) {
  uint8_t x, y;
  int8_t dx, dy;

  do {
    x = sys_rand(0, MAP_SIZE);
    y = sys_rand(0, MAP_SIZE);
    dx = x - s_x;
    dy = y - s_y;
  } while ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) < SPAWN_DISTANCE);

  return ROOM_ID(x, y);
}

room_t random_room(void) {
  uint8_t x = sys_rand(0, MAP_SIZE);
  uint8_t y = sys_rand(0, MAP_SIZE);

  return ROOM_ID(x, y);
}

bool room_is_taken(room_t room) {
  return (s_coins[ROOM_ROW(room)] & BIT(ROOM_COL(room))) ||
         room == s_exit_room || (room == s_key_room && !s_has_key) ||
         get_room_type(room) != ROOM_NORMAL;
}

bool is_dead_end(room_t room) {
  uint8_t ways = 0;

  for (uint8_t i = 0; i < SIDE_COUNT; i++)
    if (s_is_open_at(ROOM_COL(room), ROOM_ROW(room), i))
      ways++;

  return ways == 1;
}

void reveal_map(void) {
  for (uint8_t y = 0; y < MAP_SIZE; y++)
    s_visited[y] = (map_row_t)((1u << MAP_SIZE) - 1);

  s_has_map = s_map_wanted = true;
}

bool has_map(void) { return s_has_map; }

bool take_map_request(void) {
  bool wanted = s_map_wanted;
  s_map_wanted = false;
  return wanted;
}

/* breadth first search outwards from the target until it touches `from` */
room_t next_room_towards(room_t from, room_t to, uint8_t *side) {
  static const int8_t offset[SIDE_COUNT] = {-ROOM_STRIDE, -1, 1, ROOM_STRIDE};
  room_t queue[MAP_CAPACITY * MAP_CAPACITY];
  map_row_t seen[MAP_CAPACITY] = {0};
  room_t head = 0, tail = 0;

  queue[tail++] = to;
  seen[ROOM_ROW(to)] = BIT(ROOM_COL(to));

  while (head < tail) {
    room_t room = queue[head++];

    for (uint8_t i = 0; i < SIDE_COUNT; i++) {
      if (!s_is_open_at(ROOM_COL(room), ROOM_ROW(room), i))
        continue;

      room_t next = room + offset[i];
      if (next == from) {
        *side = OPPOSITE(i);
        return room;
      }

      if (!(seen[ROOM_ROW(next)] & BIT(ROOM_COL(next)))) {
        seen[ROOM_ROW(next)] |= BIT(ROOM_COL(next));
        queue[tail++] = next;
      }
    }
  }

  *side = SIDE_TOP; /* unreachable: every floor is fully connected */
  return from;
}

static bool s_has_coin(void) { return s_coins[s_y] & BIT(s_x); }

/*
 * Every room opens north or west (or both), so there is always a route
 * from any room to any other.
 */
static void s_generate_floor(void) {
  for (uint8_t y = 0; y < MAP_SIZE; y++) {
    s_open_north[y] = s_open_west[y] = s_coins[y] = s_visited[y] = 0;

    for (uint8_t x = 0; x < MAP_SIZE; x++) {
      bool north = y > 0, west = x > 0;

      if (north && west && !rand_chance(LOOP_PERCENT)) {
        north = rand_chance(NORTH_PERCENT);
        west = !north;
      }

      if (north)
        s_open_north[y] |= BIT(x);
      if (west)
        s_open_west[y] |= BIT(x);
    }
  }

  /* the exit is far away; the key is elsewhere, in a dead end if possible */
  s_has_key = s_has_map = s_map_wanted = false;
  clear_room_types();
  s_exit_room = pick_far_room();
  s_key_room = s_exit_room;
  for (cfg_u8 i = 0; i < KEY_TRIES || s_key_room == s_exit_room; i++) {
    room_t room = random_room();
    if (room == s_exit_room || room == get_player_room())
      continue;

    s_key_room = room;
    if (is_dead_end(room))
      break;
  }

  place_room_types();

  s_secret_room = random_room();
  s_secret_side = sys_rand(0, SIDE_COUNT);
  for (uint8_t i = 0; i < SIDE_COUNT; i++) { /* it has to be a wall */
    if (!s_is_open_at(ROOM_COL(s_secret_room), ROOM_ROW(s_secret_room),
                      s_secret_side))
      break;
    s_secret_side = (s_secret_side + 1) % SIDE_COUNT;
  }

  bool any_coin = false;
  for (uint8_t y = 0; y < MAP_SIZE; y++) {
    for (uint8_t x = 0; x < MAP_SIZE; x++) {
      room_t room = ROOM_ID(x, y);
      if (room != get_player_room() && !room_is_taken(room) &&
          rand_chance(s_coin_chance)) {
        s_coins[y] |= BIT(x);
        any_coin = true;
      }
    }
  }

  /* a floor always has at least one coin */
  while (!any_coin) {
    room_t room = random_room();
    if (room == get_player_room() || room_is_taken(room))
      continue;

    s_coins[ROOM_ROW(room)] |= BIT(ROOM_COL(room));
    any_coin = true;
  }

  s_visited[s_y] |= BIT(s_x);
  place_floor_items();
}

bool has_key(void) { return s_has_key; }

void draw_objective_icon(uint8_t x, uint8_t y, bool exit_stairs) {
  draw_icon(x, y, exit_stairs ? s_stairs_icon : s_key_icon,
            exit_stairs ? COLOUR_LIME : COLOUR_GOLD, 1);
}

static void s_draw_key_hud(void) {
  if (!s_has_key)
    return;

  fill_rect(KEY_HUD_X - 1, KEY_HUD_Y - 1, CENTRE_SIZE + 2, CENTRE_SIZE + 2,
            COLOUR_BLACK);
  draw_icon(KEY_HUD_X, KEY_HUD_Y, s_key_icon, COLOUR_GOLD, CENTRE_SCALE);
}

void redraw_minimap(void) {
  if (!MAP_FITS)
    return;

  /* a framed black panel, so the cells stand out from the bricks */
  fill_rect(MAP_X - MAP_PAD, MAP_Y - MAP_PAD, MAP_PANEL, MAP_PANEL, MAP_BORDER);
  fill_rect(MAP_X - 1, MAP_Y - 1, MAP_PIXELS + 2, MAP_PIXELS + 2, COLOUR_BLACK);

  for (uint8_t y = 0; y < MAP_SIZE; y++) {
    for (uint8_t x = 0; x < MAP_SIZE; x++) {
      uint16_t colour = MAP_UNSEEN;

      if (x == s_x && y == s_y)
        colour = MAP_HERE;
      else if (enemy_in_room(ROOM_ID(x, y)))
        colour = MAP_ENEMY;
      else if (item_in_room(ROOM_ID(x, y)) != ITEM_NONE)
        colour = MAP_ITEM;
      else if ((s_visited[y] & BIT(x)) && ROOM_ID(x, y) == s_exit_room)
        colour = MAP_EXIT;
      else if ((s_visited[y] & BIT(x)) && ROOM_ID(x, y) == s_key_room &&
               !s_has_key)
        colour = MAP_KEY;
      else if (s_visited[y] & BIT(x))
        colour = s_coins[y] & BIT(x)
                     ? MAP_COIN
                     : room_type_map_colour(ROOM_ID(x, y), MAP_VISITED);

      uint8_t px = MAP_X + x * MAP_PITCH, py = MAP_Y + y * MAP_PITCH;
      fill_rect(px, py, MAP_CELL, MAP_CELL, colour);

      /*
       * Open sides of the rooms you've been in, drawn in the gap between two
       * cells. The maze edge is never open, so x - 1 and y - 1 are safe.
       */
      if ((s_open_west[y] & BIT(x)) && (s_visited[y] & (BIT(x) | BIT(x - 1))))
        fill_rect(px - 1, py, 1, MAP_CELL, MAP_BORDER);
      if ((s_open_north[y] & BIT(x)) &&
          ((s_visited[y] | s_visited[y - 1]) & BIT(x)))
        fill_rect(px, py - 1, MAP_CELL, 1, MAP_BORDER);
    }
  }
}

static void s_draw_view_room(uint8_t x, uint8_t y) {
  uint8_t left = VIEW_OFFSET + x * VIEW_CELL + VIEW_MARGIN;
  uint8_t top = VIEW_OFFSET + y * VIEW_CELL + VIEW_MARGIN;
  uint8_t icon_x = left + (VIEW_ROOM - ICON_PIXELS) / 2;
  uint8_t icon_y = top + (VIEW_ROOM - ICON_PIXELS) / 2;
  room_t room = ROOM_ID(x, y);
  bool here = x == s_x && y == s_y;

  if (here) /* a white outline: you are here */
    fill_rect(left - 1, top - 1, VIEW_ROOM + 2, VIEW_ROOM + 2, COLOUR_WHITE);
  fill_rect(left, top, VIEW_ROOM, VIEW_ROOM, MAP_VISITED);

  /* hallways to the west and north; the neighbours draw the other two */
  if (s_open_west[y] & BIT(x))
    fill_rect(left - 2 * VIEW_MARGIN, top + VIEW_HALL_INSET, 2 * VIEW_MARGIN,
              VIEW_HALL, MAP_VISITED);
  if (s_open_north[y] & BIT(x))
    fill_rect(left + VIEW_HALL_INSET, top - 2 * VIEW_MARGIN, VIEW_HALL,
              2 * VIEW_MARGIN, MAP_VISITED);

  /* one icon per room, the most urgent first */
  if (here)
    draw_icon(icon_x, icon_y, s_player_icon, COLOUR_WHITE, 1);
  else if (enemy_in_room(room)) {
    draw_icon(icon_x, icon_y, s_enemy_icon, COLOUR_BLACK, 1);
    fill_rect(icon_x + 2, icon_y + 2, 1, 2, COLOUR_RED); /* eyes */
    fill_rect(icon_x + 5, icon_y + 2, 1, 2, COLOUR_RED);
  } else if (item_in_room(room) != ITEM_NONE)
    draw_item_icon(item_in_room(room), icon_x, icon_y, 1);
  else if (room == s_key_room && !s_has_key)
    draw_objective_icon(icon_x, icon_y, false);
  else if (room == s_exit_room)
    draw_icon(icon_x, icon_y, s_has_key ? s_stairs_icon : s_locked_icon,
              s_has_key ? COLOUR_LIME : LOCKED_COLOUR, 1);
  else if (s_coins[y] & BIT(x))
    fill_circle(icon_x + ICON_PIXELS / 2, icon_y + ICON_PIXELS / 2,
                VIEW_COIN_R, MAP_COIN);
  else
    draw_room_type_icon(get_room_type(room), icon_x, icon_y);
}

void draw_full_map(void) {
  fill_rect(0, 0, SCREEN_W, SCREEN_W, COLOUR_BLACK);

  for (uint8_t y = 0; y < MAP_SIZE; y++)
    for (uint8_t x = 0; x < MAP_SIZE; x++)
      s_draw_view_room(x, y);
}

void render_current_room(void) {
  for (uint8_t row = 0; row < ROOM_TILES; row++) {
    for (uint8_t col = 0; col < ROOM_TILES; col++) {
      bool wall = row != 1 && col != 1; /* corner */

      if (col == 1 && row != 1)
        wall = !s_is_open(row == 0 ? SIDE_TOP : SIDE_BOTTOM);
      if (row == 1 && col != 1)
        wall = !s_is_open(col == 0 ? SIDE_LEFT : SIDE_RIGHT);

      if (wall)
        put_image(col * TILE, row * TILE, IMG_wall_width, IMG_wall_height,
                  IMG_wall_rows, 0);
      else
        fill_rect(col * TILE, row * TILE, TILE, TILE, COLOUR_BLACK);
    }
  }

  /* clear the margins the 3x3 grid doesn't cover */
  fill_rect(ROOM_PIXELS, 0, SCREEN_W - ROOM_PIXELS, SCREEN_W, COLOUR_BLACK);
  fill_rect(0, ROOM_PIXELS, SCREEN_W, SCREEN_W - ROOM_PIXELS, COLOUR_BLACK);

  if (get_player_room() == s_secret_room) { /* the crack that gives it away */
    uint8_t x = s_arms[s_secret_side].x + TILE / 2;
    uint8_t y = s_arms[s_secret_side].y + TILE / 2;
    fill_rect(x, y - 6, 2, 4, COLOUR_BLACK);
    fill_rect(x - 2, y - 2, 2, 4, COLOUR_BLACK);
    fill_rect(x, y + 2, 2, 4, COLOUR_BLACK);
  }

  redraw_coin();
  paint_room_floor();

  uint8_t digits = digit_count(s_floor);
  fill_rect(0, 0, CHARS(digits) + 2 * digits - 1, FONT_HEIGHT * 2,
            COLOUR_BLACK);
  print_number(s_floor, 2, 0, 0, COLOUR_WHITE, COLOUR_BLACK);

  redraw_minimap();
  draw_item_hud();
  draw_lives();
  s_draw_key_hud();
  stop_sparkle();
  draw_torches(ROOM_TORCH_LEFT_X,
               ROOM_TORCH_HIT ? NO_TORCH : ROOM_TORCH_RIGHT_X, ROOM_TORCH_Y);
}

void set_coin_generation_chance(uint8_t percentage) {
  s_coin_chance = percentage;
}

void init_rooms(void) {
  s_x = s_y = MAP_START;
  s_floor = 1;
  reset_items();
  reset_status();
  s_generate_floor();
  reset_enemies();
}

static bool s_overlaps(const character *const player, const area_t *a) {
  return rect_intersects_rect(player->x, player->y, player->width,
                              player->height, a->x, a->y, a->w, a->h);
}

bool colliding_with_walls(const character *const player) {
  for (uint8_t i = 0; i < SIDE_COUNT; i++) {
    if (s_overlaps(player, &s_corners[i]))
      return true;
    if (!s_is_open(i) && s_overlaps(player, &s_arms[i]))
      return true;
  }

  return false;
}

static void s_wipe(uint8_t side) {
  for (uint8_t i = 0; i < SCREEN_W; i += WIPE_STEP) {
    uint8_t rev = SCREEN_W - WIPE_STEP - i;

    switch (side) {
    case SIDE_TOP:
      fill_rect(0, i, SCREEN_W, WIPE_STEP, COLOUR_BLACK);
      break;
    case SIDE_BOTTOM:
      fill_rect(0, rev, SCREEN_W, WIPE_STEP, COLOUR_BLACK);
      break;
    case SIDE_LEFT:
      fill_rect(i, 0, WIPE_STEP, SCREEN_W, COLOUR_BLACK);
      break;
    default:
      fill_rect(rev, 0, WIPE_STEP, SCREEN_W, COLOUR_BLACK);
      break;
    }

    nucleo_f031k6_delay(WIPE_DELAY_MS);
  }
}

static void s_take_exit(uint8_t side) {
  character *const player = get_character();

  switch (side) {
  case SIDE_TOP:
    s_y--;
    player->y = SCREEN_W - player->height - ENTRY_GAP;
    break;
  case SIDE_LEFT:
    s_x--;
    player->x = SCREEN_W - player->width - ENTRY_GAP;
    break;
  case SIDE_RIGHT:
    s_x++;
    player->x = ENTRY_GAP;
    break;
  default:
    s_y++;
    player->y = ENTRY_GAP;
    break;
  }

  s_visited[s_y] |= BIT(s_x);

  enter_room_type();
  s_wipe(side);
  render_current_room();
  player->oldx = player->x, player->oldy = player->y;
  render_character();

  enter_room_enemies();
}

/*
 * A big icon in the middle of the room. Pixels with someone standing on them
 * are left out, so it can be repainted at any time without flicker.
 */
void draw_centre_icon(const uint8_t *rows, uint16_t colour) {
  const character *p = get_character();

  for (uint8_t row = 0; row < ICON_PIXELS; row++) {
    for (uint8_t col = 0; col < ICON_PIXELS; col++) {
      uint8_t x = CENTRE_X + col * CENTRE_SCALE;
      uint8_t y = CENTRE_Y + row * CENTRE_SCALE;

      if ((rows[row] & (0x80 >> col)) &&
          !rect_intersects_rect(p->x, p->y, p->width, p->height, x, y,
                                CENTRE_SCALE, CENTRE_SCALE) &&
          !enemy_covers(x, y, CENTRE_SCALE, CENTRE_SCALE))
        fill_rect(x, y, CENTRE_SCALE, CENTRE_SCALE, colour);
    }
  }
}

/* the key, stairs and treasure are gone the moment you touch them */
uint16_t floor_colour(uint8_t x, uint8_t y) {
  if (get_player_room() == s_exit_room && !s_has_key)
    return art_pixel(s_locked_icon, x - CENTRE_X, y - CENTRE_Y, CENTRE_SCALE)
               ? LOCKED_COLOUR
               : COLOUR_BLACK;

  return room_type_colour(x, y);
}

bool art_pixel(const uint8_t *rows, uint8_t x, uint8_t y, uint8_t scale) {
  uint8_t size = ICON_PIXELS * scale; /* scale is 1 or 2 */
  if (x >= size || y >= size) /* including left of or above it */
    return false;

  return rows[y >> (scale - 1)] & (0x80 >> (x >> (scale - 1)));
}

/* puts back whatever is in the middle of the room */
void redraw_coin(void) {
  if (s_has_coin())
    draw_coin(COIN_X, COIN_Y);
  draw_room_item();
  draw_room_feature();

  room_t here = get_player_room();
  if (here == s_key_room && !s_has_key)
    draw_centre_icon(s_key_icon, COLOUR_GOLD);
  else if (here == s_exit_room)
    draw_centre_icon(s_has_key ? s_stairs_icon : s_locked_icon,
                     s_has_key ? COLOUR_LIME : LOCKED_COLOUR);
}

/* up the stairs: a new floor, starting in the middle of this room */
static void s_next_floor(void) {
  character *const player = get_character();

  if (s_floor < UINT8_MAX)
    s_floor++;
  clear_message();
  s_generate_floor();
  reset_enemies();

  s_wipe(SIDE_TOP);
  print_text("Floor", 5, 2, BANNER_X, BANNER_Y, COLOUR_WHITE, COLOUR_BLACK);
  print_number(s_floor, 2, BANNER_NUMBER_X, BANNER_Y, COLOUR_GOLD,
               COLOUR_BLACK);

  play_sound_effect(JINGLE_NOTE_1, JINGLE_NOTE_MS);
  nucleo_f031k6_delay(JINGLE_NOTE_MS);
  play_sound_effect(JINGLE_NOTE_2, JINGLE_NOTE_MS);
  nucleo_f031k6_delay(JINGLE_NOTE_MS);
  play_sound_effect(JINGLE_NOTE_3, JINGLE_NOTE_MS);
  nucleo_f031k6_delay(FLOOR_BANNER_MS);
  play_music(get_game_music()); /* the new floor's theme */

  resume_infobox(); /* the banner doesn't cost any time */
  render_current_room();
  player->oldx = player->x, player->oldy = player->y;
  render_character();
}

void animate_room(void) {
  if (s_has_coin() && step_coin(COIN_X, COIN_Y))
    render_enemies(); /* keep the enemy in front of the coin */

  if (step_sparkle()) {
    render_character(); /* repair anything the sparks crossed */
    render_enemies();
  }

  step_items();
  step_room_type();
  step_status();
  step_torches();
}

void remove_coin(void) {
  if (!s_has_coin())
    return;

  s_coins[s_y] &= (map_row_t)~BIT(s_x);
  fill_circle(COIN_X, COIN_Y, COIN_R, COLOUR_BLACK);
}

/* a glimpse of the hoard behind the wall, then back with the coins */
static void s_open_secret(void) {
  uint32_t start = nucleo_f031k6_millis;
  s_secret_room = (room_t)-1;

  s_wipe(s_secret_side);
  for (uint8_t y = 40; y <= 88; y += 24)
    for (uint8_t x = 40; x <= 88; x += 24)
      draw_coin(x, y);
  play_sound_effect(KEY_SOUND_NOTE, KEY_SOUND_MS);
  nucleo_f031k6_delay(SECRET_SHOW_MS);
  s_wipe(s_secret_side);

  render_current_room();
  render_character();
  for (uint8_t i = 0; i < SECRET_COINS; i++)
    inc_infobox_coins();
  streak_coin();
  show_message("Secret!", COLOUR_GOLD);
  resume_infobox(); /* looking costs no time */
  resume_enemies(nucleo_f031k6_millis - start);
}

/* true once you've leaned on the cracked wall for long enough */
static bool s_leaning(const character *player) {
  character probe = *player;
  if (s_secret_side == SIDE_TOP)
    probe.y--;
  else if (s_secret_side == SIDE_LEFT)
    probe.x--;
  else if (s_secret_side == SIDE_RIGHT)
    probe.x++;
  else
    probe.y++;

  if (get_player_room() != s_secret_room || s_is_open(s_secret_side) ||
      !s_overlaps(&probe, &s_arms[s_secret_side]))
    s_lean_ms = nucleo_f031k6_millis;

  return nucleo_f031k6_millis - s_lean_ms >= SECRET_PUSH_MS;
}

void step_rooms(void) {
  const character *player = get_character();

  if (s_has_coin() &&
      rect_intersects_circle(player->x, player->y, player->width,
                             player->height, COIN_X, COIN_Y, COIN_R)) {
    remove_coin();
    inc_infobox_coins();
    streak_coin();
    start_sparkle(COIN_X, COIN_Y);
    render_character();
    play_sound_effect(COIN_SOUND_NOTE, COIN_SOUND_MS);
    return;
  }

  if (s_leaning(player)) {
    s_open_secret();
    return;
  }

  static bool was_on_centre = false;
  static const area_t centre = {CENTRE_X, CENTRE_Y, CENTRE_SIZE, CENTRE_SIZE};
  bool on_centre = s_overlaps(player, &centre);
  bool arrived = on_centre && !was_on_centre;
  was_on_centre = on_centre;

  if (on_centre && get_player_room() == s_key_room && !s_has_key) {
    s_has_key = true;
    fill_rect(CENTRE_X, CENTRE_Y, CENTRE_SIZE, CENTRE_SIZE, COLOUR_BLACK);
    render_character();
    s_draw_key_hud();
    redraw_minimap();
    show_message("Key!", COLOUR_GOLD);
    play_sound_effect(KEY_SOUND_NOTE, KEY_SOUND_MS);
    return;
  }

  if (on_centre && get_player_room() == s_exit_room) {
    if (s_has_key) {
      s_next_floor();
      return;
    }
    if (arrived)
      show_message("Locked!", COLOUR_WHITE);
  }

  for (uint8_t side = 0; side < SIDE_COUNT; side++) {
    if (s_is_open(side) && s_overlaps(player, &s_doors[side])) {
      s_take_exit(side);
      return;
    }
  }
}