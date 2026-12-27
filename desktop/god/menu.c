/**
 * @file: desktop/god/menu.c
 * @desc: God mode menu - drawn over the window, the game waits meanwhile
 * @auth: James Farrelly (C24402114)
 *
 * The game's settings are variables here (see gen.awk). Everything else is
 * changed through the functions the wrappers next to this file add.
 */

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <display.h>
#include <enemy.h>
#include <font5x7.h>
#include <god.h>
#include <items.h>
#include <nucleo_f031k6/clock.h>
#include <room_types.h>
#include <rooms.h>
#include <status.h>

#include <god_list.inc> /* s_sections, s_settings and god_value */

#define ARRAY_LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* a canvas twice the LCD's size, so names fit */
#define CANVAS_W 256
#define CANVAS_H 320
#define LINE_H 9
#define CHAR_W 6
#define ROWS_SHOWN 30
#define LIST_Y 22
#define MAX_ROWS 128

bool god_invincible, god_freeze_enemies, god_freeze_time;
static bool s_used;

bool god_used(void) { return s_used; }
void god_new_run(void) { s_used = false; }

/* ------------------------------------------------------- "{SETTING}" text */

const char *god_text(const char *text) {
  static char out[64];
  size_t n = 0;

  while (*text && n < sizeof(out) - 12) {
    const char *end = *text == '{' ? strchr(text, '}') : NULL;
    int i = GOD_COUNT;

    if (end)
      for (i = 0; i < GOD_COUNT; i++)
        if (strlen(s_settings[i].name) == (size_t)(end - text - 1) &&
            !strncmp(s_settings[i].name, text + 1, end - text - 1))
          break;

    if (i < GOD_COUNT) {
      n += snprintf(out + n, sizeof(out) - n, "%d", god_value[i]);
      text = end + 1;
    } else
      out[n++] = *text++;
  }

  out[n] = '\0';
  return out;
}

size_t god_strlen(const char *text) { return strlen(god_text(text)); }

void god_print_text(const char *text, size_t len, uint8_t scale, uint8_t x,
                    uint8_t y, uint16_t colour, uint16_t bg) {
  if (strchr(text, '{')) {
    text = god_text(text);
    len = strlen(text);
  }

  print_text(text, len, scale, x, y, colour, bg);
}

/* --------------------------------------------------------------- settings */

static bool s_named(int i, const char *part) {
  return strstr(s_settings[i].name, part) != NULL;
}

static bool s_is_colour(int i) {
  const char *name = s_settings[i].name;

  return s_named(i, "COLOUR") || s_named(i, "_EDGE") ||
         (!strncmp(name, "MAP_", 4) && i != GOD_MAP_SIZE);
}

static void s_limit(int id, int low, int high) {
  if (god_value[id] < low)
    god_value[id] = low;
  if (god_value[id] > high)
    god_value[id] = high;
}

/*
 * The desktop has wide types and big arrays, so what's left are the limits of
 * the 128 x 160 screen, and values that would crash or hang the game.
 */
static void s_sanitise(void) {
  for (int i = 0; i < GOD_COUNT; i++) {
    int low = 0, high = 65535;

    if (s_named(i, "_MS"))
      low = 1; /* several of these are divided by */
    if (s_named(i, "SPIKE_") && s_named(i, "_MS"))
      high = 20000; /* a whole cycle is counted in 16 bits */
    if (s_named(i, "_PERCENT"))
      high = s_named(i, "TEMPO") ? 65535 : 100;
    if (s_named(i, "TEMPO") && s_named(i, "_PERCENT"))
      low = 1;
    if (s_named(i, "_TIME_S") || s_named(i, "_COIN_TARGET") ||
        s_named(i, "TIME_S_M"))
      low = 1, high = 999; /* three digits fit the info box */
    if (s_named(i, "PENALTY_S") || s_named(i, "BONUS_S"))
      high = i == GOD_STREAK_BONUS_S ? 9 : 999; /* 9: the message's width */
    if (s_named(i, "_SHIFT"))
      high = 15;
    if (s_named(i, "EIGHTHS"))
      high = 32; /* five times as slow, twice over, still fits */
    if (s_named(i, "_MOVE_MS"))
      high = i == GOD_PLAYER_MOVE_MS ? 2000 : 10000;

    s_limit(i, low, high);
  }

  /* array sizes in god_capacity.h */
  s_limit(GOD_MAX_ENEMIES, 1, 200);
  s_limit(GOD_NUM_AMBUSHERS, 0, MAX_ENEMIES);
  s_limit(GOD_EASY_ENEMY_COUNT, 0, MAX_ENEMIES);
  s_limit(GOD_MEDIUM_ENEMY_COUNT, 0, MAX_ENEMIES);
  s_limit(GOD_HARD_ENEMY_COUNT, 0, MAX_ENEMIES);
  s_limit(GOD_MAP_SIZE, 2, 16); /* bigger can't be drawn on the screen */
  s_limit(GOD_ITEMS_PER_FLOOR, 1, 200);
  s_limit(GOD_HARD_ITEMS_PER_FLOOR, 0, ITEMS_PER_FLOOR);

  s_limit(GOD_MAX_LIVES, 1, 999);
  s_limit(GOD_TREASURE_COINS, 1, 99); /* the message's width */
  s_limit(GOD_SPAWN_DISTANCE, 0, 2 * (MAP_SIZE / 2)); /* or it never finds one */
  s_limit(GOD_ENTRY_GAP, 1, 40); /* further would be inside a wall */
  s_limit(GOD_PLAYER_START_X, 43, 70);
  s_limit(GOD_PLAYER_START_Y, 43, 68);
  s_limit(GOD_PLAYER_STEPS_PER_FRAME, 1, 255);
  s_limit(GOD_WALK_STRIDE, 1, 255);
  s_limit(GOD_SPARK_STEPS, 0, 255);
  s_limit(GOD_SPARK_SPACING, 0, 255);
  s_limit(GOD_STREAK_FOR_LIFE, 0, 255);
  s_limit(GOD_KICK_FALL_HZ, 0, (KICK_START_HZ - 1) / KICK_MS);

  /* the wipe steps across 128 pixels, so it must divide into it */
  s_limit(GOD_WIPE_STEP, 1, 128);
  while (128 % WIPE_STEP)
    god_value[GOD_WIPE_STEP]--;

  /* the maze needs room for you, the key, the exit and a coin */
  static const int rooms[] = {GOD_WEB_ROOMS, GOD_SPIKE_ROOMS,
                              GOD_SHRINE_ROOMS, GOD_TREASURE_ROOMS};
  for (int i = 0; i < ARRAY_LEN(rooms); i++) {
    s_limit(rooms[i], 0, 252);
    while (god_value[rooms[i]] &&
           TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS + WEB_ROOMS >
               MAP_SIZE * MAP_SIZE - 4)
      god_value[rooms[i]]--;
  }

  s_limit(GOD_RANDOM_COIN_PERCENT_MAX, RANDOM_COIN_PERCENT_MIN, 100);
  s_limit(GOD_RANDOM_TIME_S_MAX, RANDOM_TIME_S_MIN, 999);
  s_limit(GOD_RANDOM_COIN_TARGET_MAX, RANDOM_COIN_TARGET_MIN, 999);
}

void god_apply(void) {
  god_apply_enemies();
  god_apply_items();
  god_apply_modes();
}

/* every change goes through here */
static void s_set(int id, int value) {
  int size = MAP_SIZE;
  int special = TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS + WEB_ROOMS;
  int treasure = TREASURE_ROOMS, shrine = SHRINE_ROOMS, spike = SPIKE_ROOMS;

  god_value[id] = value;
  s_sanitise();
  god_apply();

  /* these can't change under a floor's feet: build a new one */
  if (size != MAP_SIZE ||
      special != TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS + WEB_ROOMS ||
      treasure != TREASURE_ROOMS || shrine != SHRINE_ROOMS ||
      spike != SPIKE_ROOMS)
    god_new_floor();
}

#include "overrides.inc"

/* ------------------------------------------------------------------- rows */

typedef struct row {
  char label[40], value[14];
  void (*change)(int arg, int by); /* left and right */
  void (*act)(int arg);            /* enter */
  int arg;
} row_t;

enum page {
  PAGE_MAIN,
  PAGE_PLAYER,
  PAGE_ITEMS,
  PAGE_ENEMIES,
  PAGE_MAP,
  PAGE_TABLES,
  PAGE_SECTIONS,
  PAGE_SETTINGS
};

static row_t s_rows[MAX_ROWS];
static int s_count;
static enum page s_page;
static int s_section, s_cursor[PAGE_SETTINGS + 1];
static int s_give = ITEM_SHIELD, s_place = ITEM_SHIELD, s_table = 0;
static char s_status[40]; /* what the last action did */

static const char *const s_items[] = {"Shield",  "Hourglass", "Freeze", "Map",
                                      "Boots",   "Lure",      "Chest"};
static const char *const s_tables[] = {"Easy", "Medium", "Hard", "Chest"};
static const char *const s_types[] = {"Treasure", "Shrine", "Spikes", "Web",
                                      "Normal"};

static row_t *s_add(const char *label, void (*change)(int, int),
                    void (*act)(int), int arg) {
  row_t *row = &s_rows[s_count < MAX_ROWS - 1 ? s_count++ : s_count];

  snprintf(row->label, sizeof(row->label), "%s", label);
  row->value[0] = '\0';
  row->change = change;
  row->act = act;
  row->arg = arg;
  return row;
}

static void s_number(row_t *row, int value) {
  snprintf(row->value, sizeof(row->value), "%d", value);
}

static void s_word(row_t *row, const char *word) {
  snprintf(row->value, sizeof(row->value), "%s", word);
}

static int s_wrap(int value, int count) {
  return ((value % count) + count) % count;
}

/* settings, on their own page or among the others */
static void s_change_setting(int id, int by) {
  static const uint16_t palette[] = {
      COLOUR_BLACK,  COLOUR_WHITE, COLOUR_SILVER, COLOUR_GRAY,
      COLOUR_RED,    COLOUR_MAROON, COLOUR_ORANGE, COLOUR_GOLD,
      COLOUR_YELLOW, COLOUR_LIME,  COLOUR_GREEN,  COLOUR_CYAN,
      COLOUR_PINK};

  if (s_is_colour(id)) { /* step through named colours */
    int at = by > 0 ? -1 : 0;
    for (int i = 0; i < ARRAY_LEN(palette); i++)
      if (palette[i] == god_value[id])
        at = i;
    s_set(id, palette[s_wrap(at + (by > 0 ? 1 : -1), ARRAY_LEN(palette))]);
  } else
    s_set(id, god_value[id] + by);
}

static void s_reset_setting(int id) { s_set(id, s_start[id]); }

static void s_setting_row(const char *label, int id) {
  row_t *row = s_add(label, s_change_setting, s_reset_setting, id);

  if (s_is_colour(id))
    snprintf(row->value, sizeof(row->value), "0x%04x", god_value[id]);
  else
    s_number(row, god_value[id]);
}

static void s_open(int page) {
  s_page = (enum page)page;
  s_status[0] = '\0';
}

static void s_open_section(int section) {
  s_section = section;
  s_cursor[PAGE_SETTINGS] = 0;
  s_open(PAGE_SETTINGS);
}

static void s_reset_all(int unused) {
  (void)unused;
  for (int i = 0; i < GOD_COUNT; i++)
    god_value[i] = s_start[i];
  for (int table = 0; table < 4; table++)
    for (int slot = 0; slot < ITEM_TABLE_SIZE; slot++)
      god_table_set(table, slot, s_start_tables[table][slot]);
  god_invincible = god_freeze_enemies = god_freeze_time = false;
  s_set(GOD_MAP_SIZE, god_value[GOD_MAP_SIZE]);
  god_new_floor();
  snprintf(s_status, sizeof(s_status), "Everything reset, new floor");
}

/* player */
static void s_toggle(int which, int by) {
  bool *flags[] = {&god_invincible, &god_freeze_time, &god_freeze_enemies};
  (void)by;
  *flags[which] = !*flags[which];
}
static void s_toggle_act(int which) { s_toggle(which, 1); }

static void s_toggle_row(const char *label, int which, bool on) {
  s_word(s_add(label, s_toggle, s_toggle_act, which), on ? "ON" : "off");
}

static void s_lives(int u, int by) {
  (void)u;
  god_set_lives(get_lives() + by);
}
static void s_coins(int u, int by) {
  (void)u;
  god_set_coins(god_coins() + by);
}
static void s_time(int u, int by) {
  (void)u;
  god_set_time(god_time() + by);
}
static void s_key(int u) {
  (void)u;
  god_give_key();
  snprintf(s_status, sizeof(s_status), "You have the key");
}

/* items */
static void s_pick_give(int u, int by) {
  (void)u;
  s_give = s_wrap(s_give + by, ITEM_NONE);
}
static void s_do_give(int u) {
  (void)u;
  god_give_item(s_give);
  snprintf(s_status, sizeof(s_status), "Given: %s", s_items[s_give]);
}
static void s_pick_place(int u, int by) {
  (void)u;
  s_place = s_wrap(s_place + by, ITEM_NONE);
}
static void s_do_place(int u) {
  (void)u;
  god_place_item(s_place);
  snprintf(s_status, sizeof(s_status), "Placed: %s", s_items[s_place]);
}
static void s_clear_items(int u) {
  (void)u;
  god_remove_items();
  snprintf(s_status, sizeof(s_status), "Floor cleared of items");
}

/* enemies */
static void s_enemy_count(int u, int by) {
  (void)u;
  god_set_enemy_count(god_enemy_count() + by);
}
static void s_spawn(int here) {
  god_spawn_enemy(here);
  snprintf(s_status, sizeof(s_status), "Enemies allowed: %d of %d",
           god_enemy_count(), MAX_ENEMIES);
}
static void s_remove(int all) {
  if (all)
    god_set_enemy_count(0);
  else
    god_remove_enemy();
  snprintf(s_status, sizeof(s_status), "Enemies allowed: %d", god_enemy_count());
}

/* map */
static void s_column(int u, int by) {
  (void)u;
  god_teleport(s_wrap(god_column() + by, MAP_SIZE), god_row());
}
static void s_row(int u, int by) {
  (void)u;
  god_teleport(god_column(), s_wrap(god_row() + by, MAP_SIZE));
}
static void s_floor(int u, int by) {
  (void)u;
  god_set_floor(get_floor() + by);
}
static void s_rebuild(int next) {
  if (next)
    god_next_floor();
  else
    god_new_floor();
  snprintf(s_status, sizeof(s_status), "New layout, floor %d", get_floor());
}
static void s_wall(int side, int by) {
  (void)by;
  god_set_wall(side, !god_wall_open(side));
}
static void s_wall_act(int side) { s_wall(side, 1); }
static void s_type(int u, int by) {
  (void)u;
  int type = god_room_type();
  for (int tries = 0; tries <= ROOM_NORMAL; tries++) {
    type = s_wrap(type + by, ROOM_NORMAL + 1);
    if (god_set_room_type(type))
      break; /* types with a count of 0 are skipped */
  }
}
static void s_coin(int u, int by) {
  (void)u;
  (void)by;
  god_set_coin(!god_coin_here());
}
static void s_coin_act(int u) { s_coin(u, 1); }
static void s_move_here(int exit) {
  if (exit)
    god_exit_here();
  else
    god_key_here();
  snprintf(s_status, sizeof(s_status), "The %s is in this room",
           exit ? "exit" : "key");
}
static void s_reveal(int u) {
  (void)u;
  reveal_map();
  snprintf(s_status, sizeof(s_status), "Map opens when you close this");
}

/* item spawn tables */
static void s_pick_table(int u, int by) {
  (void)u;
  s_table = s_wrap(s_table + by, ARRAY_LEN(s_tables));
}
static void s_entry(int slot, int by) {
  /* the chest also has "slowed" (ITEM_CHEST) and "penalty" (ITEM_NONE) */
  int count = s_table == 3 ? ITEM_NONE + 1 : ITEM_NONE;
  god_table_set(s_table, slot,
                s_wrap(god_table_get(s_table, slot) + by, count));
}

static int s_current_count_id(void) {
  switch (get_enemy_difficulty()) {
  case ENEMY_EASY:
    return GOD_EASY_ENEMY_MOVE_MS;
  case ENEMY_MEDIUM:
    return GOD_MEDIUM_ENEMY_MOVE_MS;
  case ENEMY_HARD:
    return GOD_HARD_ENEMY_MOVE_MS;
  default:
    return GOD_ENDLESS_BASE_MOVE_MS;
  }
}

static void s_build(void) {
  s_count = 0;

  switch (s_page) {
  case PAGE_MAIN:
    s_add("Player", NULL, s_open, PAGE_PLAYER);
    s_add("Items", NULL, s_open, PAGE_ITEMS);
    s_add("Enemies", NULL, s_open, PAGE_ENEMIES);
    s_add("Map", NULL, s_open, PAGE_MAP);
    s_add("Item spawn tables", NULL, s_open, PAGE_TABLES);
    s_add("All settings", NULL, s_open, PAGE_SECTIONS);
    s_add("Reset everything", NULL, s_reset_all, 0);
    break;

  case PAGE_PLAYER:
    s_toggle_row("Invincible", 0, god_invincible);
    s_number(s_add("Lives", s_lives, NULL, 0), get_lives());
    s_number(s_add("Coins", s_coins, NULL, 0), god_coins());
    if (god_time() < 0)
      s_word(s_add("Time left", NULL, NULL, 0), "no timer");
    else
      s_number(s_add("Time left (s)", s_time, NULL, 0), god_time());
    s_toggle_row("Stop the timer", 1, god_freeze_time);
    s_setting_row("Speed: ms per pixel (lower=faster)", GOD_PLAYER_MOVE_MS);
    s_add("Give me the key", NULL, s_key, 0);
    break;

  case PAGE_ITEMS:
    s_word(s_add("Give me (enter)", s_pick_give, s_do_give, 0),
           s_items[s_give]);
    s_word(s_add("Place in this room (enter)", s_pick_place, s_do_place, 0),
           s_items[s_place]);
    s_add("Remove all items on this floor", NULL, s_clear_items, 0);
    s_setting_row("Items per floor", GOD_ITEMS_PER_FLOOR);
    s_setting_row("Items per floor on Hard", GOD_HARD_ITEMS_PER_FLOOR);
    s_setting_row("Freeze lasts (ms)", GOD_FREEZE_MS);
    s_setting_row("Boots last (ms)", GOD_BOOTS_MS);
    s_setting_row("Lure lasts (ms)", GOD_LURE_MS);
    break;

  case PAGE_ENEMIES:
    s_toggle_row("Freeze enemies", 2, god_freeze_enemies);
    s_number(s_add("How many", s_enemy_count, NULL, 0), god_enemy_count());
    s_add("Spawn one in this room", NULL, s_spawn, 1);
    s_add("Spawn one far away", NULL, s_spawn, 0);
    s_add("Remove one", NULL, s_remove, 0);
    s_add("Remove all", NULL, s_remove, 1);
    s_setting_row("Speed: ms per pixel (lower=faster)", s_current_count_id());
    s_setting_row("Most allowed", GOD_MAX_ENEMIES);
    s_setting_row("Ambushers (of most allowed)", GOD_NUM_AMBUSHERS);
    break;

  case PAGE_MAP:
    s_number(s_add("Teleport: column", s_column, NULL, 0), god_column() + 1);
    s_number(s_add("Teleport: row", s_row, NULL, 0), god_row() + 1);
    s_number(s_add("Floor number", s_floor, NULL, 0), get_floor());
    s_add("New layout for this floor", NULL, s_rebuild, 0);
    s_add("Go to the next floor", NULL, s_rebuild, 1);
    {
      static const char *const sides[SIDE_COUNT] = {
          "Door north", "Door west", "Door east", "Door south"};
      for (int side = 0; side < SIDE_COUNT; side++)
        s_word(s_add(sides[side], s_wall, s_wall_act, side),
               god_wall_open(side) ? "open" : "wall");
    }
    s_word(s_add("This room is", s_type, NULL, 0), s_types[god_room_type()]);
    s_word(s_add("Coin here", s_coin, s_coin_act, 0),
           god_coin_here() ? "yes" : "no");
    s_add("Move the key here", NULL, s_move_here, 0);
    s_add("Move the exit here", NULL, s_move_here, 1);
    s_add("Reveal the map", NULL, s_reveal, 0);
    s_setting_row("Rooms along each side", GOD_MAP_SIZE);
    s_setting_row("Extra routes (%)", GOD_LOOP_PERCENT);
    break;

  case PAGE_TABLES:
    s_word(s_add("Table", s_pick_table, NULL, 0), s_tables[s_table]);
    for (int slot = 0; slot < ITEM_TABLE_SIZE; slot++) {
      char label[16];
      int item = god_table_get(s_table, slot);
      snprintf(label, sizeof(label), "Slot %d", slot + 1);
      s_word(s_add(label, s_entry, NULL, slot),
             s_table == 3 && item == ITEM_CHEST  ? "Slowed"
             : s_table == 3 && item == ITEM_NONE ? "Penalty"
                                                 : s_items[item]);
    }
    break;

  case PAGE_SECTIONS:
    for (int section = 0; section < ARRAY_LEN(s_sections); section++)
      for (int i = 0; i < GOD_COUNT; i++)
        if (s_settings[i].section == section) {
          s_add(s_sections[section], NULL, s_open_section, section);
          break;
        }
    break;

  case PAGE_SETTINGS:
    for (int i = 0; i < GOD_COUNT; i++)
      if (s_settings[i].section == s_section)
        s_setting_row(s_settings[i].name, i);
    break;
  }
}

/* ---------------------------------------------------------------- drawing */

static uint32_t s_canvas[CANVAS_H][CANVAS_W];

/* the menu keeps lower case, whatever the game is set to */
#undef FONT_LOWERCASE
#define FONT_LOWERCASE 1
static const uint8_t s_menu_font[] = {
#include "font_main.inc"
};

static void s_box(int x, int y, int w, int h, uint32_t rgb) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++)
      s_canvas[j][i] = 0xff000000u | rgb;
}

static void s_write(int x, int y, const char *text, uint32_t rgb) {
  for (; *text && x + CHAR_W <= CANVAS_W; text++, x += CHAR_W) {
    const uint8_t *glyph = &s_menu_font[(*text - 32) * FONT_WIDTH];

    for (int col = 0; col < FONT_WIDTH; col++)
      for (int bit = 0; bit < FONT_HEIGHT; bit++)
        if (glyph[col] & (1 << bit))
          s_canvas[y + bit][x + col] = 0xff000000u | rgb;
  }
}

static void s_draw(SDL_Renderer *renderer, SDL_Texture *texture) {
  static const char *const titles[] = {"",        "Player", "Items",
                                       "Enemies", "Map",    "Spawn tables",
                                       "Settings"};
  char title[48];
  int cursor = s_cursor[s_page];
  int top = cursor < ROWS_SHOWN ? 0 : cursor - ROWS_SHOWN + 1;

  s_box(0, 0, CANVAS_W, CANVAS_H, 0x101018);
  snprintf(title, sizeof(title), "GOD MODE  %s",
           s_page == PAGE_SETTINGS ? s_sections[s_section] : titles[s_page]);
  s_write(4, 4, title, 0xffd700);
  s_box(0, 15, CANVAS_W, 1, 0xffd700);

  for (int i = top; i < s_count && i < top + ROWS_SHOWN; i++) {
    int y = LIST_Y + (i - top) * LINE_H;
    bool on = i == cursor;

    if (on)
      s_box(0, y - 1, CANVAS_W, LINE_H, 0x304080);
    s_write(4, y, s_rows[i].label, on ? 0xffffff : 0xc0c0c0);
    s_write(CANVAS_W - 4 - CHAR_W * (int)strlen(s_rows[i].value), y,
            s_rows[i].value, 0x60ff80);
  }

  s_write(4, CANVAS_H - 26, s_status, 0xffd700);
  s_write(4, CANVAS_H - 17, "Arrows move/change  Ctrl x10  PgUp/Dn 100",
          0x808090);
  s_write(4, CANVAS_H - 8, "Enter pick  Bksp back  Shift close", 0x808090);

  SDL_UpdateTexture(texture, NULL, s_canvas, sizeof(s_canvas[0]));
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, NULL, NULL);
  SDL_RenderPresent(renderer);
}

/* ------------------------------------------------------------------- loop */

/* returns false when the menu should close */
static bool s_key_press(SDL_Keycode key, bool ctrl) {
  int *cursor = &s_cursor[s_page];
  const row_t *row = &s_rows[*cursor];
  int by = 0;

  switch (key) {
  case SDLK_LSHIFT:
  case SDLK_RSHIFT:
    return false;
  case SDLK_ESCAPE:
  case SDLK_BACKSPACE:
    if (s_page == PAGE_MAIN)
      return false;
    s_open(s_page == PAGE_SETTINGS ? PAGE_SECTIONS : PAGE_MAIN);
    break;
  case SDLK_UP:
  case SDLK_w:
    *cursor = s_wrap(*cursor - 1, s_count);
    break;
  case SDLK_DOWN:
  case SDLK_s:
    *cursor = s_wrap(*cursor + 1, s_count);
    break;
  case SDLK_LEFT:
  case SDLK_a:
    by = ctrl ? -10 : -1;
    break;
  case SDLK_RIGHT:
  case SDLK_d:
    by = ctrl ? 10 : 1;
    break;
  case SDLK_PAGEDOWN:
    by = -100;
    break;
  case SDLK_PAGEUP:
    by = 100;
    break;
  case SDLK_RETURN:
  case SDLK_KP_ENTER:
  case SDLK_SPACE:
    if (row->act)
      row->act(row->arg);
    break;
  default:
    break;
  }

  if (by && row->change)
    row->change(row->arg, by);

  return true;
}

void god_menu(SDL_Window *window, SDL_Renderer *renderer) {
  SDL_Texture *texture =
      SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                        SDL_TEXTUREACCESS_STREAMING, CANVAS_W, CANVAS_H);
  if (!texture)
    return;

  (void)window;
  SDL_RenderSetLogicalSize(renderer, CANVAS_W, CANVAS_H);

  uint32_t opened = desktop_ticks();
  bool open = true;
  s_used = true;
  s_open(PAGE_MAIN);

  while (open) {
    s_build();
    if (s_cursor[s_page] >= s_count)
      s_cursor[s_page] = 0;
    s_draw(renderer, texture);

    SDL_Event event;
    if (!SDL_WaitEventTimeout(&event, 100))
      continue;

    if (event.type == SDL_QUIT) {
      SDL_Quit();
      exit(0);
    }
    if (event.type == SDL_KEYDOWN)
      open = s_key_press(event.key.keysym.sym,
                         event.key.keysym.mod & KMOD_CTRL);
  }

  SDL_DestroyTexture(texture);
  SDL_RenderSetLogicalSize(renderer, SCREEN_W, SCREEN_H);

  nucleo_f031k6_millis = desktop_ticks();
  god_redraw(nucleo_f031k6_millis - opened);
}
