/**
 * @file: end_screen.c
 * @desc: Animated win and loss screens
 */

#include <string.h>

#include <backdrop.h>
#include <display.h>
#include <end_screen.h>
#include <enemy.h>
#include <fx.h>
#include <highscore.h>
#include <images_data.h>
#include <infobox.h>
#include <nucleo_f031k6/clock.h>
#include <rooms.h>
#include <scenes.h>
#include <status.h>
#include <strings.h>
#include <game_config.h>

#define STR_END_WIN "You Win!"
#define STR_END_WIN_LEN LEN(STR_END_WIN)
#define STR_END_LOSE "You Lose"
#define STR_END_LOSE_LEN LEN(STR_END_LOSE)
#define STR_END_WIN_SUB "All coins found!"
#define STR_END_WIN_SUB_LEN LEN(STR_END_WIN_SUB)
#define STR_END_LOSE_SUB "Time's up!"
#define STR_END_LOSE_SUB_LEN LEN(STR_END_LOSE_SUB)
#define STR_END_DEAD_SUB "No lives left!"
#define STR_END_DEAD_SUB_LEN LEN(STR_END_DEAD_SUB)
#define STR_END_PROMPT "Press enter"
#define STR_END_PROMPT_LEN LEN(STR_END_PROMPT)

#define TITLE_SCALE 2
#define TEXT_SCALE 1
#define TITLE_Y 14
#define SUBTITLE_Y 34
#define PROMPT_Y 112

#define PILLAR_W 6
#define PILLAR_H 126
#define TORCH_LEFT_X 14
#define TORCH_RIGHT_X 107
#define TORCH_Y 52

/* win: spinning coin above a dancing hero */
#define COIN_CX (SCREEN_W / 2)
#define COIN_CY 62
#define HERO_X ((SCREEN_W - IMG_char_front_width) / 2)
#define HERO_Y 84
#define DANCE_FRAMES 4
#define SPARKLE_OFFSET 24 /* either side, clear of the coin */

/* statistics */
#define STAT_PITCH 7 /* a scale 1 character and its gap */
#define LOSS_STAT_Y 58
#define LOSS_STAT_GAP 16
#define WIN_STAT_Y 101
#define WIN_COINS_X 10
#define WIN_FLOOR_X 72

static bool s_won, s_prompt_visible;

static void s_draw_prompt(bool visible) {
  s_prompt_visible = visible;
  print_text(STRING(END_PROMPT), TEXT_SCALE,
             CENTER_X(STR_END_PROMPT_LEN, TEXT_SCALE), PROMPT_Y,
             visible ? COLOUR_WHITE : COLOUR_BLACK, COLOUR_BLACK);
}

static uint8_t s_digits(uint16_t value) {
  uint8_t digits = 1;
  for (uint16_t limit = 10; value >= limit && digits < 5; limit *= 10)
    digits++;

  return digits;
}

/* "label value", with its left edge at x */
static void s_draw_stat(const char *label, uint16_t value, uint8_t x, uint8_t y,
                        uint16_t colour) {
  uint8_t len = strlen(label);

  print_text(label, len, TEXT_SCALE, x, y, colour, COLOUR_BLACK);
  print_number(value, TEXT_SCALE, x + (len + 1) * STAT_PITCH, y, colour,
               COLOUR_BLACK);
}

static void s_centre_stat(const char *label, uint16_t value, uint8_t y,
                          uint16_t colour) {
  uint8_t chars = strlen(label) + 1 + s_digits(value);

  s_draw_stat(label, value, (SCREEN_W - chars * STAT_PITCH + 2) / 2, y, colour);
}

static void s_draw_loss_stats(void) {
  uint16_t coins = get_infobox_coins();

  s_centre_stat("Coins", coins, LOSS_STAT_Y, COLOUR_GOLD);
  s_centre_stat("Floor", get_floor(), LOSS_STAT_Y + LOSS_STAT_GAP,
                COLOUR_WHITE);

  if (get_enemy_difficulty() != ENEMY_ENDLESS)
    return;

  highscore_submit(coins); /* only saved if it is a record */

  if (coins > get_start_best())
    print_title("NEW BEST!", 9, TITLE_SCALE, (SCREEN_W - 9 * 12 + 2) / 2,
               LOSS_STAT_Y + 2 * LOSS_STAT_GAP, COLOUR_LIME, COLOUR_BLACK);
  else
    s_centre_stat("Best", highscore_get(), LOSS_STAT_Y + 2 * LOSS_STAT_GAP,
                  COLOUR_SILVER);
}

static void s_draw_hero(uint8_t frame) {
  /* stand, step, stand, other step */
  put_image(HERO_X, HERO_Y, IMG_char_front_width, IMG_char_front_height,
            (frame & 1) ? IMG_char_front_mov_rows : IMG_char_front_rows,
            (frame & 2) ? ORIENTATION_HORIZONTAL : 0);
}

void draw_end_screen(bool won) {
  s_won = won;
  clear_message(); /* or the final score would be hidden */
  stop_sparkle();

  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);
  draw_bricks(0, 0, PILLAR_W, PILLAR_H);
  draw_bricks(SCREEN_W - PILLAR_W, 0, PILLAR_W, PILLAR_H);
  draw_torches(TORCH_LEFT_X, TORCH_RIGHT_X, TORCH_Y);

  if (won) {
    print_title(STRING(END_WIN), TITLE_SCALE,
               CENTER_X(STR_END_WIN_LEN, TITLE_SCALE), TITLE_Y, COLOUR_GREEN,
               COLOUR_BLACK);
    print_text(STRING(END_WIN_SUB), TEXT_SCALE,
               CENTER_X(STR_END_WIN_SUB_LEN, TEXT_SCALE), SUBTITLE_Y,
               COLOUR_GOLD, COLOUR_BLACK);
    draw_coin(COIN_CX, COIN_CY);
    s_draw_hero(0);
    s_draw_stat("Coins", get_infobox_coins(), WIN_COINS_X, WIN_STAT_Y,
                COLOUR_GOLD);
    s_draw_stat("Floor", get_floor(), WIN_FLOOR_X, WIN_STAT_Y, COLOUR_WHITE);
  } else {
    print_title(STRING(END_LOSE), TITLE_SCALE,
               CENTER_X(STR_END_LOSE_LEN, TITLE_SCALE), TITLE_Y, COLOUR_RED,
               COLOUR_BLACK);
    if (get_lives() == 0)
      print_text(STRING(END_DEAD_SUB), TEXT_SCALE,
                 CENTER_X(STR_END_DEAD_SUB_LEN, TEXT_SCALE), SUBTITLE_Y,
                 COLOUR_WHITE, COLOUR_BLACK);
    else
      print_text(STRING(END_LOSE_SUB), TEXT_SCALE,
                 CENTER_X(STR_END_LOSE_SUB_LEN, TEXT_SCALE), SUBTITLE_Y,
                 COLOUR_WHITE, COLOUR_BLACK);
    s_draw_loss_stats();
  }

  s_draw_prompt(true);
  render_infobox(); /* final coins and time */
}

void step_end_screen(void) {
  static uint32_t dance_ms = 0, sparkle_ms = 0;
  static uint8_t frame = 0;
  uint32_t now = nucleo_f031k6_millis;

  step_torches();

  bool visible = (now / PROMPT_BLINK_MS) % 2 == 0;
  if (visible != s_prompt_visible)
    s_draw_prompt(visible);

  if (!s_won)
    return;

  step_coin(COIN_CX, COIN_CY);
  step_sparkle();

  if (now - sparkle_ms >= SPARKLE_MS) {
    sparkle_ms = now;
    static bool left = false;
    left = !left;
    start_sparkle(left ? COIN_CX - SPARKLE_OFFSET : COIN_CX + SPARKLE_OFFSET,
                  COIN_CY);
  }

  if (now - dance_ms >= DANCE_MS) {
    dance_ms = now;
    frame = (frame + 1) % DANCE_FRAMES;
    s_draw_hero(frame);
  }
}