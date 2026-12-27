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
#include <mode_fx.h>
#include <nucleo_f031k6/clock.h>
#include <rooms.h>
#include <scenes.h>
#include <scenes/menu_scene.h>
#include <status.h>
#include <util.h>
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
#define STR_END_NEXT "Next:"
#define STR_END_NEXT_LEN LEN(STR_END_NEXT)

#define TITLE_SCALE 2
#define TEXT_SCALE 1
#define TITLE_Y 8
#define SUBTITLE_Y 26

/* the options, along the bottom */
#define OPTION_Y(i) (95 + (i) * 17)
#define OPTION_X 7 /* between the pillars */
#define OPTION_W (SCREEN_W - 2 * OPTION_X)
#define MARKER_W 2
#define MARKER_H 8
#define NEXT_GAP 4 /* between "Next:" and the mode's name */

#define PILLAR_W 6
#define PILLAR_H 126
#define TORCH_LEFT_X 14
#define TORCH_RIGHT_X 107
#define TORCH_Y 52

/* win: spinning coin above a dancing hero */
#define COIN_CX (SCREEN_W / 2)
#define COIN_CY 46
#define HERO_X ((SCREEN_W - IMG_char_front_width) / 2)
#define HERO_Y 58
#define DANCE_FRAMES 4
#define SPARKLE_OFFSET 24 /* either side, clear of the coin */

/* statistics */
#define STAT_PITCH 7 /* a scale 1 character and its gap */
#define LOSS_STAT_Y 40
#define LOSS_STAT_GAP 13
#define WIN_STAT_Y 76
#define WIN_COINS_X 10
#define WIN_FLOOR_X 72
#define SUMMARY_Y 86 /* between the stats and the options */
#define SUMMARY_HURT_X 10
#define SUMMARY_COMBO_X 64

static bool s_won, s_quit;
static end_choice_t s_options[2];
static uint8_t s_num_options, s_selected;

static void s_draw_option(uint8_t i) {
  uint8_t y = OPTION_Y(i);

  fill_rect(OPTION_X, y, OPTION_W, FONT_HEIGHT * 2, COLOUR_BLACK);
  if (i == s_selected) {
    fill_rect(OPTION_X, y + 3, MARKER_W, MARKER_H, COLOUR_WHITE);
    fill_rect(OPTION_X + OPTION_W - MARKER_W, y + 3, MARKER_W, MARKER_H,
              COLOUR_WHITE);
  }

  switch (s_options[i]) {
  case END_NEXT: { /* "Next:", small, then the name as the menu has it */
    uint8_t mode = get_mode() + 1;
    uint8_t label_w = TEXT_WIDTH(STR_END_NEXT_LEN, TEXT_SCALE) + NEXT_GAP;
    uint8_t x =
        (SCREEN_W - label_w - TEXT_WIDTH(mode_name_length(mode), 2)) / 2;

    print_text(STRING(END_NEXT), TEXT_SCALE, x, y + FONT_HEIGHT, COLOUR_SILVER,
               COLOUR_BLACK);
    draw_mode_name(mode, x + label_w, y);
    break;
  }
  case END_RESTART:
    print_text(STRING(PAUSE_OPTION_RESTART), 2,
               CENTER_X(STR_PAUSE_OPTION_RESTART_LEN, 2), y, COLOUR_YELLOW,
               COLOUR_BLACK);
    break;
  default:
    print_text(STRING(PAUSE_OPTION_HOME_MENU), 2,
               CENTER_X(STR_PAUSE_OPTION_HOME_MENU_LEN, 2), y, COLOUR_RED,
               COLOUR_BLACK);
    break;
  }
}

static void s_show_options(void) {
  s_num_options = 0;
  s_selected = 0;

  if (!s_won)
    s_options[s_num_options++] = END_RESTART;
  else if (get_mode() == MODE_FX_EASY || get_mode() == MODE_FX_MEDIUM)
    s_options[s_num_options++] = END_NEXT;
  if (s_quit)
    s_selected = s_num_options; /* they were on their way there */
  s_options[s_num_options++] = END_HOME;

  for (uint8_t i = 0; i < s_num_options; i++)
    s_draw_option(i);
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
  uint8_t chars = strlen(label) + 1 + digit_count(value);

  s_draw_stat(label, value, (SCREEN_W - chars * STAT_PITCH + 2) / 2, y, colour);
}

static void s_draw_loss_stats(void) {
  uint16_t coins = get_infobox_coins();

  s_centre_stat("Coins", coins, LOSS_STAT_Y, COLOUR_GOLD);
  s_centre_stat("Floor", get_floor(), LOSS_STAT_Y + LOSS_STAT_GAP,
                COLOUR_WHITE);

  if (get_enemy_difficulty() != ENEMY_ENDLESS)
    return;

  highscore_submit(coins, get_floor()); /* only saved if a record */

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

void draw_end_screen(bool won, bool quit) {
  s_won = won;
  s_quit = quit;
  clear_message(); /* or the final score would be hidden */
  stop_sparkle();

  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);
  draw_bricks(0, 0, PILLAR_W, PILLAR_H);
  draw_bricks(SCREEN_W - PILLAR_W, 0, PILLAR_W, PILLAR_H);
  draw_torches(TORCH_LEFT_X, TORCH_RIGHT_X, TORCH_Y);

  if (won) {
    print_title(STRING(END_WIN), TITLE_SCALE,
               CENTER_X(STR_END_WIN_LEN, TITLE_SCALE), TITLE_Y, COLOUR_LIME,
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
    /* giving up has its own screen, but in Endless it just ends the run */
    if (quit && get_enemy_difficulty() != ENEMY_ENDLESS) {
      print_title(STRING(END_QUIT), TITLE_SCALE,
                  CENTER_X(STR_END_QUIT_LEN, TITLE_SCALE), TITLE_Y,
                  COLOUR_SILVER, COLOUR_BLACK);
      print_text(STRING(END_QUIT_SUB), TEXT_SCALE,
                 CENTER_X(STR_END_QUIT_SUB_LEN, TEXT_SCALE), SUBTITLE_Y,
                 COLOUR_WHITE, COLOUR_BLACK);
    } else {
      print_title(STRING(END_LOSE), TITLE_SCALE,
                  CENTER_X(STR_END_LOSE_LEN, TITLE_SCALE), TITLE_Y, COLOUR_RED,
                  COLOUR_BLACK);
      if (get_lives() == 0)
        print_text(STRING(END_DEAD_SUB), TEXT_SCALE,
                   CENTER_X(STR_END_DEAD_SUB_LEN, TEXT_SCALE), SUBTITLE_Y,
                   COLOUR_WHITE, COLOUR_BLACK);
      else if (quit)
        print_text(STRING(END_ENDED_SUB), TEXT_SCALE,
                   CENTER_X(STR_END_ENDED_SUB_LEN, TEXT_SCALE), SUBTITLE_Y,
                   COLOUR_WHITE, COLOUR_BLACK);
      else
        print_text(STRING(END_LOSE_SUB), TEXT_SCALE,
                   CENTER_X(STR_END_LOSE_SUB_LEN, TEXT_SCALE), SUBTITLE_Y,
                   COLOUR_WHITE, COLOUR_BLACK);
    }
    s_draw_loss_stats();
  }

  s_draw_stat(STR_END_HURT, get_lives_lost(), SUMMARY_HURT_X, SUMMARY_Y,
              COLOUR_RED);
  s_draw_stat(STR_END_COMBO, get_best_streak(), SUMMARY_COMBO_X, SUMMARY_Y,
              COLOUR_CYAN);

  s_show_options();
  render_infobox(); /* final coins and time */
}

static void s_animate(void) {
  static uint32_t dance_ms = 0, sparkle_ms = 0;
  static uint8_t frame = 0;
  uint32_t now = nucleo_f031k6_millis;

  step_torches();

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

end_choice_t step_end_screen(const input_status *const input) {
  s_animate();

  uint8_t previous = s_selected;
  if (step_options(input, s_num_options, &s_selected)) {
    s_draw_option(previous);
    s_draw_option(s_selected);
  }

  return (input->trigger & BUTTON_ENTER) ? s_options[s_selected] : END_NOTHING;
}
