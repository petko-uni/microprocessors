/**
 * @file: infobox.c
 * @desc: Information box (HUD) implementation - displays coins and timer
 * @auth: James Farrelly (C24402114)
 */

#include "colours.h"
#include <nucleo_f031k6/clock.h>

#include <debug.h>
#include <display.h>
#include <font5x7.h>
#include <highscore.h>
#include <music.h>
#include <game_config.h>
#include <status.h>
#include <strings.h>
#include <util.h>

#include <infobox.h>

/* a line along the top, numbers below it, and a bar under each number */
#define BOX_Y 128
#define BOX_H 32
#define VALUE_Y (BOX_Y + 5)
#define BAR_Y (BOX_Y + 23)
#define BAR_W 58
#define BAR_H 5
#define LEFT_X 3
#define RIGHT_X (SCREEN_W - LEFT_X - BAR_W)
#define RIGHT_END (SCREEN_W - LEFT_X)
#define ICON_Y (VALUE_Y + 3)
#define COINS_X (LEFT_X + 11) /* after the icon */
#define PITCH (FONT_WIDTH * 2 + 2) /* one character at scale 2 */
#ifndef GOD_MODE
#define COIN_SCALE(digits, target) 2
#else /* god mode's long counts need the small font to fit */
#define COIN_SCALE(digits, target)                                             \
  ((target) && (digits) + digit_count(target) >= 5 ? 1 : 2)
#endif

static const uint8_t s_coin_icon[] = {0x3c, 0x7e, 0xfb, 0xfb,
                                      0xfb, 0xfb, 0x7e, 0x3c};

static uint32_t s_last_ms = 0;
static uint16_t s_elapsed_ms = 0;
static bool s_should_render_infobox = true;
static cfg_u8 s_infobox_coins_count = 0, s_infobox_coins_target = 0;
static uint16_t s_infobox_time = 0, s_infobox_time_tick = 0;

static void s_bar(uint8_t x, uint16_t value, uint16_t full, uint16_t colour) {
  uint8_t filled = value >= full ? BAR_W : value * BAR_W / full;

  fill_rect(x, BAR_Y, filled, BAR_H, colour);
  fill_rect(x + filled, BAR_Y, BAR_W - filled, BAR_H, HUD_EMPTY_COLOUR);
}

static void s_render_coins(void) {
  uint16_t count = s_infobox_coins_count, target = s_infobox_coins_target;
  uint8_t digits = digit_count(count);
  uint8_t scale = COIN_SCALE(digits, target);
  uint8_t pitch = scale == 2 ? PITCH : FONT_WIDTH + 2;

  print_number(count, scale, COINS_X, VALUE_Y,
               count < target ? COLOUR_WHITE : COLOUR_GOLD, COLOUR_BLACK);

  if (target) {
    uint8_t x = COINS_X + digits * pitch;
    print_text(STRING(INFOBOX_COINS_SEPARATOR), scale, x, VALUE_Y, COLOUR_SILVER,
               COLOUR_BLACK);
    print_number(target, scale, x + pitch, VALUE_Y, COLOUR_SILVER,
                 COLOUR_BLACK);
    s_bar(LEFT_X, count, target, COLOUR_GOLD);
  }
}

static void s_render_time(void) {
  if (s_infobox_time == 0) { /* Endless: the score to beat */
    uint16_t best = highscore_get();
    if (s_infobox_coins_count > best)
      best = s_infobox_coins_count;

    print_number(best, 2, RIGHT_END + 2 - digit_count(best) * PITCH, VALUE_Y,
                 COLOUR_GOLD, COLOUR_BLACK);
    return;
  }

  uint16_t left = s_infobox_time_tick;
  uint16_t colour = left > TEMPO_LOW_1_S   ? COLOUR_LIME
                    : left > TEMPO_LOW_3_S ? COLOUR_GOLD
                                           : COLOUR_RED;
  uint8_t x = RIGHT_END + 2 - (digit_count(left) + 1) * PITCH;

  /* wipe the digit left behind when the number gets shorter */
  fill_rect(x - PITCH, VALUE_Y, PITCH, FONT_HEIGHT * 2, COLOUR_BLACK);
  print_number(left, 2, x, VALUE_Y, colour, COLOUR_BLACK);
  print_text(STRING(INFOBOX_TIME_SUFFIX_S), 2, RIGHT_END + 2 - PITCH, VALUE_Y,
             colour, COLOUR_BLACK);
  s_bar(RIGHT_X, left, s_infobox_time, colour);
}

static void s_try_render_infobox_data(void) {
  if (s_should_render_infobox && !message_showing()) {
    s_render_time(); /* first: its wipe can reach the coins */
    s_render_coins();
    s_should_render_infobox = false;
  }
}

void render_infobox(void) {
  fill_rect(0, BOX_Y, SCREEN_W, BOX_H, COLOUR_BLACK);
  fill_rect(0, BOX_Y, SCREEN_W, 1, HUD_LINE_COLOUR);
  draw_icon(LEFT_X, ICON_Y, s_coin_icon, COLOUR_GOLD, 1);

  if (s_infobox_time == 0) /* Endless has no bars: say what the right one is */
    print_text(STRING(INFOBOX_TITLE_BEST), 1,
               RIGHT_END + 2 - STR_INFOBOX_TITLE_BEST_LEN * (FONT_WIDTH + 2),
               BAR_Y - 1, COLOUR_SILVER, COLOUR_BLACK);

  s_should_render_infobox = true;
  s_try_render_infobox_data();
}

void init_infobox() {
  DBG_INFO("Initializing infobox - time: %d, target coins: %d", s_infobox_time,
           s_infobox_coins_target);
  s_infobox_time_tick = s_infobox_time;
  s_infobox_coins_count = 0;
  s_elapsed_ms = 0;

  resume_infobox();
  set_music_tempo_by_time(s_infobox_time_tick);
}

void resume_infobox(void) { s_last_ms = nucleo_f031k6_millis; }

void step_infobox(void) {
  uint32_t now = nucleo_f031k6_millis;
  uint32_t delta = now - s_last_ms;
  s_last_ms = now;

  if (s_infobox_time_tick > 0 &&
      s_infobox_coins_count < s_infobox_coins_target) {
    s_elapsed_ms += delta;

    if (s_elapsed_ms >= 1000) {
      s_elapsed_ms -= 1000;
      s_infobox_time_tick--;
      set_music_tempo_by_time(s_infobox_time_tick);
      s_should_render_infobox = true;
    }
  }

  s_try_render_infobox_data();
}

void penalise_infobox(cfg_u8 seconds) {
  if (s_infobox_time != 0) {
    s_infobox_time_tick =
        s_infobox_time_tick > seconds ? s_infobox_time_tick - seconds : 0;
    set_music_tempo_by_time(s_infobox_time_tick);
  } else if (s_infobox_coins_count > 0) {
    s_infobox_coins_count--;
    /* clear the old digits, as the number may get shorter */
    fill_rect(COINS_X, VALUE_Y, 3 * PITCH, FONT_HEIGHT * 2, COLOUR_BLACK);
  }

  s_should_render_infobox = true;
}

void submit_endless_score(void) {
  if (s_infobox_time == 0) /* Endless mode only */
    highscore_submit(s_infobox_coins_count);
}

void set_infobox_coins(cfg_u8 coins) {
  DBG_INFO("Setting infobox coin target to %d", coins);
  s_infobox_coins_target = coins;

  s_should_render_infobox = true;
}

uint16_t get_infobox_coins(void)
{
    return s_infobox_coins_count;
}

void set_infobox_start_time(uint16_t time) {
  DBG_INFO("Setting infobox start time to %d seconds", time);
  s_infobox_time = time;
  s_infobox_time_tick = time;

  s_should_render_infobox = true;
}

void add_infobox_time(cfg_u8 seconds) {
  if (s_infobox_time == 0)
    return; /* no timer in Endless */

  s_infobox_time_tick += seconds;
  set_music_tempo_by_time(s_infobox_time_tick);
  s_should_render_infobox = true;
}

void inc_infobox_coins() {
  s_infobox_coins_count++;

  s_should_render_infobox = true;
}

uint8_t get_running_status(void) {
  if (s_infobox_time == 0)
    return RUNNING_STATUS_RUN;
  if (s_infobox_time_tick != 0 &&
      s_infobox_coins_count >= s_infobox_coins_target) {
    DBG_INFO("Game won! All coins collected with time remaining");
    return RUNNING_STATUS_WIN;
  }
  if (s_infobox_time_tick == 0 &&
      s_infobox_coins_count < s_infobox_coins_target) {
    DBG_INFO("Game lost! Time expired before collecting all coins");
    return RUNNING_STATUS_LOSS;
  }

  return RUNNING_STATUS_RUN;
}