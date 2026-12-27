/**
 * @file: help_screen.c
 * @desc: One page guide to the key, exit and items
 */

#include <string.h>

#include <display.h>
#include <help_screen.h>
#include <items.h>
#include <rooms.h>
#include <game_config.h>
#include <room_types.h>

#define ICON_X 6
#define TEXT_X 20
#define TITLE_X 26
#define TITLE_Y 3
#define FIRST_ROW_Y 14
#define ROW_PITCH 10
#define PROMPT_X 26
#define PROMPT_Y 148

static void s_text(const char *text, uint8_t x, uint8_t y, uint16_t colour) {
  print_text(text, strlen(text), 1, x, y, colour, COLOUR_BLACK);
}

void draw_help_screen(void) {
  /* in the order of item_t */
  static const char *const items[ITEM_NONE] = {
      "Blocks a hit", "+" CONFIG_TEXT(HOURGLASS_BONUS_S) " seconds",   "Stops enemies", "Shows the map",
      "Run faster",   "Draws enemies", "Good or bad?"};

  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);
  s_text("How to play", TITLE_X, TITLE_Y, COLOUR_GOLD);

  uint8_t y = FIRST_ROW_Y;

  draw_objective_icon(ICON_X, y, false);
  s_text("Find the key", TEXT_X, y, COLOUR_WHITE);
  y += ROW_PITCH;

  draw_objective_icon(ICON_X, y, true);
  s_text("Then the exit", TEXT_X, y, COLOUR_WHITE);
  y += ROW_PITCH;

  for (uint8_t i = 0; i < ITEM_NONE; i++, y += ROW_PITCH) {
    draw_item_icon((item_t)i, ICON_X, y, 1);
    s_text(items[i], TEXT_X, y, COLOUR_WHITE);
  }

  static const char *const rooms[ROOM_NORMAL] = {"Coin hoard", "Heals a life",
                                                 "Time it right",
                                                 "Slows you"};
  for (uint8_t i = 0; i < ROOM_NORMAL; i++, y += ROW_PITCH) {
    draw_room_type_icon((room_type_t)i, ICON_X, y);
    s_text(rooms[i], TEXT_X, y, COLOUR_WHITE);
  }

  s_text("Press enter", PROMPT_X, PROMPT_Y, COLOUR_SILVER);
}