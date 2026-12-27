/**
 * @file: mode_fx.c
 * @desc: Animations on the mode select screen: a scene that acts out the
 *        chosen mode, and embers rising beside the list
 * @auth: James Farrelly (C24402114)
 */

#include <stdbool.h>

#include <nucleo_f031k6/clock.h>

#include <backdrop.h>
#include <display.h>
#include <enemy.h>
#include <game_config.h>
#include <images_data.h>
#include <mode_fx.h>
#include <rand.h>
#include <rooms.h>

#define HERO_W IMG_char_right_width
#define HERO_H IMG_char_right_height
#define HERO_MAX_X (SCREEN_W - HERO_W)
#define FLOOR_Y (MODE_FX_SCENE_Y + HERO_H)
#define FLOOR_H 3
#define SHADOW_Y (FLOOR_Y - ENEMY_H)
#define COIN_W 5
#define COIN_Y (MODE_FX_SCENE_Y + 7)
#define COINS_FROM 50 /* clear of the hero and his followers */
#define STAIRS_X 112

#define NUM_EMBERS 8
#define EMBER_TOP 22
#define EMBER_HEIGHT 90
#define EMBER_LANE_X 12 /* between the left pillar and the list */
#define EMBER_LANE_W 7

static uint8_t s_mode, s_x, s_gap, s_shadows;
static uint16_t s_step_ms;
static uint8_t s_ember_x[NUM_EMBERS], s_ember_y[NUM_EMBERS];

static void s_coin(uint8_t x) {
  fill_rect(x + 1, COIN_Y, COIN_W - 2, 7, COLOUR_GOLD);
  fill_rect(x, COIN_Y + 1, COIN_W, 5, COLOUR_GOLD);
  fill_rect(x + 2, COIN_Y + 1, 1, 5, COLOUR_WHITE);
}

/* clear the strip and put the hero back at the left */
static void s_start_lap(void) {
  uint8_t coins = 0;
  s_gap = 0;
  s_shadows = 0;

  switch (s_mode) {
  case MODE_FX_EASY: /* lots of coins, nobody about */
    s_step_ms = SCENE_EASY_MS;
    coins = 6;
    break;
  case MODE_FX_MEDIUM: /* one shadow, a long way back */
    s_step_ms = SCENE_MEDIUM_MS;
    coins = 3;
    s_gap = 30;
    s_shadows = 1;
    break;
  case MODE_FX_HARD: /* fast, and it is close behind */
    s_step_ms = SCENE_HARD_MS;
    coins = 2;
    s_gap = 14;
    s_shadows = 1;
    break;
  case MODE_FX_ENDLESS: /* they keep coming */
    s_step_ms = SCENE_ENDLESS_MS;
    coins = 4;
    s_gap = 16;
    s_shadows = 2;
    break;
  case MODE_FX_RANDOM: /* anything, different every time */
    s_step_ms = sys_rand(SCENE_HARD_MS, SCENE_EASY_MS + 1);
    coins = sys_rand(1, 7);
    s_gap = sys_rand(12, 18);
    s_shadows = sys_rand(0, 3);
    break;
  default: /* Return: off to the stairs */
    s_step_ms = SCENE_MEDIUM_MS;
    break;
  }

  s_x = s_gap * s_shadows;

  fill_rect(0, MODE_FX_SCENE_Y, SCREEN_W, HERO_H, COLOUR_BLACK);
  draw_bricks(0, FLOOR_Y, SCREEN_W, FLOOR_H);

  for (uint8_t i = 0; i < coins; i++)
    s_coin(COINS_FROM + i * ((SCREEN_W - COINS_FROM) / coins));

  if (s_mode == MODE_FX_RETURN)
    draw_objective_icon(STAIRS_X, FLOOR_Y - 8, true);
}

void draw_mode_scene(uint8_t mode) {
  s_mode = mode;
  s_start_lap();
}

/* the hero walks over the coins, which takes them */
static void s_step_scene(void) {
  if (s_x >= HERO_MAX_X) {
    s_start_lap();
    return;
  }

  /* erase the columns being left behind */
  fill_rect(s_x, MODE_FX_SCENE_Y, 1, HERO_H, COLOUR_BLACK);
  for (uint8_t i = 1; i <= s_shadows; i++)
    fill_rect(s_x - i * s_gap, SHADOW_Y, 1, ENEMY_H, COLOUR_BLACK);
  s_x++;

  put_image(s_x, MODE_FX_SCENE_Y, HERO_W, HERO_H,
            (s_x / WALK_STRIDE) % 2 ? IMG_char_right_mov_rows
                                    : IMG_char_right_rows,
            0);

  for (uint8_t i = 1; i <= s_shadows; i++)
    draw_shadow(s_x - i * s_gap, SHADOW_Y, s_mode == MODE_FX_HARD, 1, 0);
}

static void s_step_embers(uint16_t colour) {
  for (uint8_t i = 0; i < NUM_EMBERS; i++) {
    put_pixel(s_ember_x[i], s_ember_y[i], COLOUR_BLACK);

    if (s_ember_y[i] <= EMBER_TOP) { /* a new one, on either side */
      s_ember_x[i] = EMBER_LANE_X + sys_rand(0, EMBER_LANE_W);
      if (i % 2)
        s_ember_x[i] = SCREEN_W - 1 - s_ember_x[i];
      s_ember_y[i] = EMBER_TOP + sys_rand(1, EMBER_HEIGHT);
    } else {
      s_ember_y[i] -= 1 + i % 3; /* at three speeds */
    }

    if (s_ember_y[i] > EMBER_TOP)
      put_pixel(s_ember_x[i], s_ember_y[i], colour);
  }
}

void step_mode_fx(uint16_t ember_colour) {
  static uint32_t scene_ms = 0, ember_ms = 0;
  uint32_t now = nucleo_f031k6_millis;

  if (now - scene_ms >= s_step_ms) {
    scene_ms = now;
    s_step_scene();
  }

  if (now - ember_ms >= EMBER_MS) {
    ember_ms = now;
    s_step_embers(ember_colour);
  }
}
