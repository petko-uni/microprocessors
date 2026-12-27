/**
 * @file: help_screen.c
 * @desc: Guide to the key, exit, items and rooms: pick one to see it acted out
 */

#include <string.h>

#include <nucleo_f031k6/clock.h>

#include <backdrop.h>
#include <display.h>
#include <enemy.h>
#include <help_screen.h>
#include <images_data.h>
#include <items.h>
#include <rooms.h>
#include <game_config.h>
#include <room_types.h>
#include <scenes.h>

#define ICON_X 6
#define TEXT_X 20
#define FIRST_ROW_Y 2
#define ROW_PITCH 10
#define ROW_Y(row) (FIRST_ROW_Y + (row) * ROW_PITCH)
#define ICON_ROWS (2 + ITEM_NONE + ROOM_NORMAL) /* key, exit, items, rooms */

/* the rows, in order */
enum {
  KEY, EXIT, SHIELD, HOURGLASS, FREEZE, MAP, BOOTS, LURE, CHEST,
  HOARD, SHRINE, SPIKES, WEB
};

/* the stage, under the list */
#define STAGE_Y 134
#define HERO_W IMG_char_right_width
#define HERO_H IMG_char_right_height
#define FLOOR_Y (STAGE_Y + HERO_H)
#define FLOOR_H 3
#define NPC_Y (FLOOR_Y - ENEMY_H)
#define ITEM_X 60
#define ITEM_Y (FLOOR_Y - 8)
#define BADGE_X 104 /* where the reward shows, past where the hero stops */
#define HERO_START 24
#define HERO_END 84
#define NPC_AHEAD 112 /* where one in the way starts */
#define SCENE_TICKS 110
#define SPIKES_DOWN_TICK 60
#define NONE 255 /* not on the stage */

static uint8_t s_row, s_tick = SCENE_TICKS;
static uint8_t s_hero, s_npc;
static bool s_got, s_chest_bad;

/* the icon on a row, counting from the top */
static void s_icon(uint8_t row, uint8_t x, uint8_t y) {
  if (row < 2)
    draw_objective_icon(x, y, row);
  else if (row < 2 + ITEM_NONE)
    draw_item_icon((item_t)(row - 2), x, y, 1);
  else
    draw_room_type_icon((room_type_t)(row - 2 - ITEM_NONE), x, y);
}

static void s_text(const char *text, uint8_t x, uint8_t y, uint16_t colour) {
  print_text(text, strlen(text), 1, x, y, colour, COLOUR_BLACK);
}

static void s_draw_row(uint8_t row) {
  static const char *const names[ICON_ROWS] = {
      "Find the key",   "Then the exit", "Blocks a hit",
      "+" CONFIG_TEXT(HOURGLASS_BONUS_S) " seconds",
      "Stops enemies",  "Shows the map", "Run faster",
      "Draws enemies",  "Good or bad?",  "Coin hoard",
      "Heals a life",   "Time it right", "Slows you"};
  bool selected = row == s_row;

  fill_rect(0, ROW_Y(row), 3, 7, selected ? COLOUR_WHITE : COLOUR_BLACK);
  s_icon(row, ICON_X, ROW_Y(row));
  s_text(names[row], TEXT_X, ROW_Y(row), selected ? COLOUR_GOLD : COLOUR_WHITE);
}

static void s_clear_stage(void) {
  fill_rect(0, STAGE_Y, SCREEN_W, HERO_H, COLOUR_BLACK);
}

/* the keys, shown on the stage between scenes */
static void s_draw_hint(void) {
  s_clear_stage();
  s_text("Right: watch", 22, STAGE_Y, COLOUR_SILVER);
  s_text("Enter: back", 26, STAGE_Y + 9, COLOUR_SILVER);
}

void draw_help_screen(void) {
  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);

  s_row = 0;
  for (uint8_t row = 0; row < ICON_ROWS; row++)
    s_draw_row(row);

  draw_bricks(0, FLOOR_Y, SCREEN_W, FLOOR_H);
  s_tick = SCENE_TICKS;
  s_draw_hint();
}

static void s_start_scene(void) {
  s_clear_stage();
  s_tick = 0;
  s_got = false;
  s_hero = HERO_START;
  s_npc = NONE;

  switch (s_row) {
  case SHIELD:
  case FREEZE: /* in the way */
    s_npc = NPC_AHEAD;
    break;
  case EXIT:
  case BOOTS:
  case LURE:
  case WEB: /* following */
    s_npc = 0;
    break;
  case CHEST:
    s_chest_bad = !s_chest_bad; /* good and bad take turns */
    break;
  default:
    break;
  }

  s_icon(s_row, ITEM_X, ITEM_Y);
}

/* the moment the hero reaches the thing */
static void s_pick_up(void) {
  s_got = true;
  fill_rect(ITEM_X, ITEM_Y, 8, 8, COLOUR_BLACK); /* taken */

  if (s_row == KEY || s_row == HOARD)
    s_icon(s_row, BADGE_X, STAGE_Y);
  else if (s_row == HOURGLASS)
    s_text("+" CONFIG_TEXT(HOURGLASS_BONUS_S), BADGE_X, STAGE_Y, COLOUR_GOLD);
  else if (s_row == SHRINE)
    s_text("+1", BADGE_X, STAGE_Y, COLOUR_LIME);
  else if (s_row == MAP)
    draw_item_icon((item_t)(MAP - 2), BADGE_X, STAGE_Y, 2);
  else if (s_row == CHEST && !s_chest_bad)
    draw_room_type_icon(ROOM_TREASURE, BADGE_X, STAGE_Y);
  else if (s_row == CHEST)
    s_npc = NPC_AHEAD;
}

/* move to x, wiping what is left behind */
static void s_move(uint8_t *at, uint8_t x, uint8_t width, uint8_t y,
                   uint8_t height) {
  if (x > *at)
    fill_rect(*at, y, x - *at, height, COLOUR_BLACK);
  else if (x < *at)
    fill_rect(x + width, y, *at - x, height, COLOUR_BLACK);
  *at = x;
}

static void s_step_hero(void) {
  uint8_t x = s_hero, speed = 1;

  /* spikes and webs stay put */
  if (!s_got && x + HERO_W > ITEM_X + 4 && s_row < SPIKES)
    s_pick_up();

  switch (s_row) {
  case EXIT:
    if (s_got) { /* down the stairs and gone */
      s_move(&s_hero, NONE, HERO_W, STAGE_Y, HERO_H);
      return;
    }
    break;
  case SHIELD:
  case FREEZE:
    speed = !s_got; /* stands there, unafraid */
    break;
  case CHEST:
    speed = !(s_got && s_chest_bad); /* a shadow was inside */
    break;
  case BOOTS:
    speed = s_got ? 3 : 1;
    break;
  case SPIKES: /* wait, then cross */
    if (s_tick < SPIKES_DOWN_TICK && x + HERO_W >= ITEM_X - 2)
      speed = 0;
    else if (s_tick == SPIKES_DOWN_TICK)
      fill_rect(ITEM_X, ITEM_Y, 8, 6, COLOUR_BLACK);
    break;
  case WEB:
    if (x + HERO_W > ITEM_X && x < ITEM_X + 8)
      speed = !(s_tick & 3);
    break;
  default:
    break;
  }

  x = x + speed > HERO_END ? HERO_END : x + speed;
  bool moving = x != s_hero;
  s_move(&s_hero, x, HERO_W, STAGE_Y, HERO_H);
  put_image(x, STAGE_Y, HERO_W, HERO_H,
            moving && (x / WALK_STRIDE) % 2 ? IMG_char_right_mov_rows
                                            : IMG_char_right_rows,
            0);
}

static void s_step_npc(void) {
  uint8_t x = s_npc;

  if (x == NONE)
    return;

  switch (s_row) {
  case SHIELD: /* runs into the shield, and is gone */
    if (s_got && x <= s_hero + HERO_W) {
      s_move(&s_npc, NONE, ENEMY_W, NPC_Y, ENEMY_H);
      return;
    }
    x -= s_got;
    break;
  case FREEZE:
    if (!s_got)
      x--;
    else
      draw_item_icon((item_t)(FREEZE - 2), x + ENEMY_W + 2, ITEM_Y, 1);
    break;
  case CHEST:
    if (x > s_hero + HERO_W + 2)
      x--;
    break;
  case EXIT: /* left behind, at the top of the stairs */
    if (x + ENEMY_W < ITEM_X)
      x++;
    break;
  case LURE: /* goes no further than the lure */
    if (x + 4 < ITEM_X)
      x++;
    break;
  default: /* chases, until it catches up */
    if (x + ENEMY_W < s_hero)
      x++;
    break;
  }

  s_move(&s_npc, x, ENEMY_W, NPC_Y, ENEMY_H);
  draw_shadow(x, NPC_Y, false, x < s_hero, 0);
}

void step_help_screen(const input_status *const input) {
  static uint32_t last_ms = 0;
  uint8_t previous = s_row;

  if (step_options(input, ICON_ROWS, &s_row)) {
    s_draw_row(previous);
    s_draw_row(s_row);
    s_tick = SCENE_TICKS;
    s_draw_hint();
  }

  if (input->trigger & BUTTON_RIGHT)
    s_start_scene();

  if (s_tick >= SCENE_TICKS || nucleo_f031k6_millis - last_ms < HELP_FRAME_MS)
    return;
  last_ms = nucleo_f031k6_millis;

  s_step_npc();
  s_step_hero();

  /* these stay where they are as the others pass over them */
  if (s_row == EXIT || s_row == LURE || s_row == WEB)
    s_icon(s_row, ITEM_X, ITEM_Y);

  if (++s_tick == SCENE_TICKS)
    s_draw_hint();
}
