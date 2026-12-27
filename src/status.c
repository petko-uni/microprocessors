/**
 * @file: status.c
 * @desc: Lives, coin streaks and pop-up messages
 */

#include <string.h>

#include <display.h>
#include <enemy.h>
#include <font5x7.h>
#include <highscore.h>
#include <infobox.h>
#include <nucleo_f031k6/clock.h>
#include <status.h>
#include <game_config.h>

#define ICON_SIZE 8

/* message strip: the inside of the infobox */
#define STRIP_X 0
#define STRIP_Y 128
#define STRIP_W 128
#define STRIP_H 32
#define MESSAGE_SCALE 2
#define MESSAGE_Y 137
#define CHAR_PITCH (FONT_WIDTH * MESSAGE_SCALE + 2)

#define MAX_STEP_MS 200u  /* longer gaps (pause) don't count */

/* hearts, on the bottom left wall: in rows, if one isn't wide enough */
#define HEART_X 7
#define HEART_Y 101
#define HEART_PITCH 9
#define HEARTS_PER_ROW 4 /* as many as the wall is wide */
#define HEART_FULL_X 3   /* where a full row starts, to fit them */

static const uint8_t s_heart[ICON_SIZE] = {0x6c, 0xfe, 0xfe, 0xfe,
                                           0x7c, 0x38, 0x10, 0x00};

static cfg_u8 s_lives = LIVES_AT_START;
static uint8_t s_streak = 0;
static uint8_t s_hurt = 0, s_best_streak = 0; /* for the end screen */
static uint16_t s_message_ms = 0, s_streak_ms = 0;
static uint32_t s_last_ms = 0;
static uint16_t s_start_best = 0;

void draw_icon(uint8_t x, uint8_t y, const uint8_t *rows, uint16_t colour,
               uint8_t scale) {
  for (uint8_t row = 0; row < ICON_SIZE; row++)
    for (uint8_t col = 0; col < ICON_SIZE; col++)
      if (rows[row] & (0x80 >> col))
        fill_rect(x + col * scale, y + row * scale, scale, scale, colour);
}

void reset_status(void) {
  s_lives = MAX_LIVES;
  s_start_best = highscore_get();
  s_streak = 0;
  s_hurt = s_best_streak = 0;
  s_streak_ms = s_message_ms = 0;
  s_last_ms = nucleo_f031k6_millis;
}

uint16_t get_start_best(void) { return s_start_best; }

void draw_lives(void) {
  bool number = MAX_LIVES > HEARTS_SHOWN; /* one heart and a number */
  uint8_t slots = number || MAX_LIVES > HEARTS_PER_ROW ? HEARTS_PER_ROW
                                                       : MAX_LIVES;
  uint8_t rows = number ? 1 : (MAX_LIVES + HEARTS_PER_ROW - 1) / HEARTS_PER_ROW;
  uint8_t left = slots < HEARTS_PER_ROW ? HEART_X : HEART_FULL_X;
  uint8_t top = HEART_Y - rows / 2 * HEART_PITCH; /* extra rows: around it */

  fill_rect(left - 2, top - 2, slots * HEART_PITCH + 3,
            (rows - 1) * HEART_PITCH + ICON_SIZE + 3, COLOUR_BLACK);

  if (number) {
    draw_icon(left, top, s_heart, COLOUR_RED, 1);
    print_number(s_lives, 1, left + HEART_PITCH + 2, top, COLOUR_WHITE,
                 COLOUR_BLACK);
    return;
  }

  for (uint8_t i = 0; i < MAX_LIVES; i++)
    draw_icon(left + i % HEARTS_PER_ROW * HEART_PITCH,
              top + i / HEARTS_PER_ROW * HEART_PITCH, s_heart,
              i < s_lives ? COLOUR_RED : COLOUR_MAROON, 1);
}

cfg_u8 get_lives(void) { return s_lives; }

uint8_t get_lives_lost(void) { return s_hurt; }

uint8_t get_best_streak(void) { return s_best_streak; }

void lose_life(void) {
  if (s_lives) {
    s_lives--;
    s_hurt++;
  }
  s_streak = 0;
  s_streak_ms = 0;
  draw_lives();
}

bool gain_life(void) {
  if (s_lives >= MAX_LIVES)
    return false;

  s_lives++;
  draw_lives();
  return true;
}

void show_message(const char *text, uint16_t colour) {
  uint8_t len = strlen(text);

  s_message_ms = MESSAGE_MS;
  fill_rect(STRIP_X, STRIP_Y, STRIP_W, STRIP_H, COLOUR_BLACK);
  print_text(text, len, MESSAGE_SCALE, (SCREEN_W - (len * CHAR_PITCH - 2)) / 2,
             MESSAGE_Y, colour, COLOUR_BLACK);
}

void clear_message(void) {
  if (!s_message_ms)
    return;

  s_message_ms = 0;
  fill_rect(STRIP_X, STRIP_Y, STRIP_W, STRIP_H, COLOUR_BLACK);
}

bool message_showing(void) { return s_message_ms != 0; }

void streak_coin(void) {
  s_streak = s_streak_ms ? s_streak + 1 : 1;
  s_streak_ms = STREAK_WINDOW_MS;
  if (s_streak > s_best_streak)
    s_best_streak = s_streak;

  if (get_enemy_difficulty() == ENEMY_ENDLESS) {
    /* no timer to add to, so a long streak restores a life */
    if (s_streak >= STREAK_FOR_LIFE && gain_life()) {
      s_streak = 0;
      show_message("+1 Life!", COLOUR_RED);
    } else if (s_streak > 1)
      show_message("Streak!", COLOUR_GOLD);
  } else if (s_streak > 1) {
    add_infobox_time(STREAK_BONUS_S);
    show_message("Streak +" CONFIG_TEXT(STREAK_BONUS_S) "s", COLOUR_GOLD);
  }
}

void step_status(void) {
  uint32_t now = nucleo_f031k6_millis;
  uint32_t elapsed = now - s_last_ms;
  s_last_ms = now;

  if (elapsed >= MAX_STEP_MS)
    return;

  s_streak_ms = s_streak_ms > elapsed ? s_streak_ms - elapsed : 0;

  if (s_message_ms && s_message_ms <= elapsed) {
    clear_message();
    render_infobox();
  } else if (s_message_ms)
    s_message_ms -= elapsed;
}