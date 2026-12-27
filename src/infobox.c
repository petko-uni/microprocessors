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
#include <status.h>
#include <strings.h>
#include <util.h>

#include <infobox.h>

#define INFOBOX_BOUNDS_X 0
#define INFOBOX_BOUNDS_Y 128
#define INFOBOX_BOUNDS_W 127
#define INFOBOX_BOUNDS_H 31

#define COINS_OFFSET_X (INFOBOX_BOUNDS_X + 5)
#define TIME_TITLE_OFFSET_X (INFOBOX_BOUNDS_W - ((FONT_WIDTH + 2) * 4) - 5)
#define TIME_S_OFFSET_X (INFOBOX_BOUNDS_W - (FONT_WIDTH * 2) - 5)
#define TIME_INF_OFFSET_X (INFOBOX_BOUNDS_W - (FONT_WIDTH * 2 * 3) - 5)
#define STATUS_OFFSET_X ((INFOBOX_BOUNDS_W / 2) - FONT_WIDTH)

#define TITLE_POS_Y (INFOBOX_BOUNDS_Y + 3)
#define VALUE_POS_Y                                                            \
  ((INFOBOX_BOUNDS_Y + INFOBOX_BOUNDS_H / 2 - FONT_HEIGHT / 2) + 2)

#define FONT_SPACER 5
#define FONTx2_BASE ((FONT_WIDTH * 2) + 2)

static uint32_t s_last_ms = 0;
static uint16_t s_elapsed_ms = 0;
static bool s_should_render_infobox = true;
static uint8_t s_infobox_coins_count = 0, s_infobox_coins_target = 0;
static uint16_t s_infobox_time = 0, s_infobox_time_tick = 0;

static void s_try_render_infobox_data() {
  if (s_should_render_infobox && !message_showing()) {
    uint8_t coins_digits = digit_count(s_infobox_coins_count);
    uint16_t coins_colour = s_infobox_coins_count < s_infobox_coins_target &&
                                    s_infobox_coins_target != 0
                                ? COLOUR_RED
                                : COLOUR_GREEN;
    print_number(s_infobox_coins_count, 2, COINS_OFFSET_X, VALUE_POS_Y,
                 coins_colour, COLOUR_BLACK);

    if (s_infobox_coins_target != 0) {
      uint8_t coins_seperator_placement =
          (FONTx2_BASE * coins_digits) + FONT_SPACER;
      uint8_t coins_target_placement =
          (FONTx2_BASE * (coins_digits + 1)) + FONT_SPACER;

      print_text(STRING(INFOBOX_COINS_SEPARATOR), 2, coins_seperator_placement,
                 VALUE_POS_Y, COLOUR_WHITE, COLOUR_BLACK);
      print_number(s_infobox_coins_target, 2, coins_target_placement,
                   VALUE_POS_Y, COLOUR_GOLD, COLOUR_BLACK);
    }

    if (s_infobox_time != 0) {
      uint8_t time_digits = digit_count(s_infobox_time_tick) + 1;
      uint8_t time_placement = (FONTx2_BASE * time_digits) + FONT_SPACER;

      if (time_digits <= 3) /* number has 1 or 2 digits */
        fill_rect(INFOBOX_BOUNDS_W - time_placement - FONTx2_BASE, VALUE_POS_Y,
                  FONT_WIDTH * 2, FONT_HEIGHT * 2, COLOUR_BLACK);

      print_number(s_infobox_time_tick, 2, INFOBOX_BOUNDS_W - time_placement,
                   VALUE_POS_Y, COLOUR_WHITE, COLOUR_BLACK);
      print_text(STRING(INFOBOX_TIME_SUFFIX_S), 2, TIME_S_OFFSET_X, VALUE_POS_Y,
                 COLOUR_WHITE, COLOUR_BLACK);
    } else
      print_text(STRING(INFOBOX_TIME_INF), 2, TIME_INF_OFFSET_X, VALUE_POS_Y,
                 COLOUR_WHITE, COLOUR_BLACK);

    s_should_render_infobox = false;
  }
}

static void s_render_infobox_header(void) {
  draw_rect(INFOBOX_BOUNDS_X, INFOBOX_BOUNDS_Y, INFOBOX_BOUNDS_W,
            INFOBOX_BOUNDS_H, COLOUR_WHITE);
  print_text(STRING(INFOBOX_TITLE_COINS), 1, COINS_OFFSET_X, TITLE_POS_Y,
             COLOUR_WHITE, COLOUR_BLACK);
  print_text(STRING(INFOBOX_TITLE_TIME), 1, TIME_TITLE_OFFSET_X, TITLE_POS_Y,
             COLOUR_WHITE, COLOUR_BLACK);
}

void render_infobox(void) {
  s_render_infobox_header();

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

void penalise_infobox(uint8_t seconds) {
  if (s_infobox_time != 0) {
    s_infobox_time_tick =
        s_infobox_time_tick > seconds ? s_infobox_time_tick - seconds : 0;
    set_music_tempo_by_time(s_infobox_time_tick);
  } else if (s_infobox_coins_count > 0) {
    s_infobox_coins_count--;
    /* clear the old digits, as the number may get shorter */
    fill_rect(COINS_OFFSET_X, VALUE_POS_Y, 3 * FONTx2_BASE, FONT_HEIGHT * 2,
              COLOUR_BLACK);
  }

  s_should_render_infobox = true;
}

void submit_endless_score(void) {
  if (s_infobox_time == 0) /* Endless mode only */
    highscore_submit(s_infobox_coins_count);
}

void set_infobox_coins(uint8_t coins) {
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

void add_infobox_time(uint8_t seconds) {
  if (s_infobox_time == 0)
    return; /* no timer in Endless */

  s_infobox_time_tick += seconds;
  set_music_tempo_by_time(s_infobox_time_tick);
  s_should_render_infobox = true;
}

void inc_infobox_coins() {
  s_infobox_coins_count++;
  DBG_DEBUG("Infobox coins incremented to %d/%d", s_infobox_coins_count,
            s_infobox_coins_target);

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