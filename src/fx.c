/**
 * @file: fx.c
 * @desc: In-game effects - spinning coin and pickup sparkle
 */

#include <nucleo_f031k6/clock.h>

#include <display.h>
#include <fx.h>
#include <game_config.h>

/* coin */
#define COIN_ROWS 8 /* rows from the middle to the edge */
#define COIN_FRAMES 6
#define COIN_SCALE_SHIFT 3 /* frame widths are in eighths */
#define SHINE_MIN_HALF_W 3
#define SHINE_W 2
#define SHINE_ROWS 4

/* sparkle */
#define SPARK_DIRS 8
#define SPARK_SIZE 2
#define SPARK_START 4

static uint8_t s_coin_frame = 0;
static uint8_t s_spark_x, s_spark_y, s_spark_step = 0;
static bool s_sparkling = false;
static uint32_t s_spark_ms = 0;

void draw_coin(uint8_t cx, uint8_t cy) {
  /* matches the outline that fill_circle draws for a radius of 8 */
  static const uint8_t half_w[COIN_ROWS] = {7, 7, 7, 6, 6, 5, 4, 2};
  static const uint8_t squash[COIN_FRAMES] = {8, 6, 3, 1, 3, 6};

  for (int dy = -(COIN_ROWS - 1); dy < COIN_ROWS; dy++) {
    int row = dy < 0 ? -dy : dy;
    int full = half_w[row];
    int w = (full * squash[s_coin_frame]) >> COIN_SCALE_SHIFT;

    /* black either side of the face, without going outside the circle */
    fill_rect(cx - full, cy + dy, full - w, 1, COLOUR_BLACK);
    fill_rect(cx - w, cy + dy, 2 * w + 1, 1, COLOUR_GOLD);
    fill_rect(cx + w + 1, cy + dy, full - w, 1, COLOUR_BLACK);

    if (w >= SHINE_MIN_HALF_W && dy < 0 && row <= SHINE_ROWS)
      fill_rect(cx - w / 2, cy + dy, SHINE_W, 1, COIN_SHINE);
  }
}

bool step_coin(uint8_t cx, uint8_t cy) {
  static uint32_t last_ms = 0;

  if (nucleo_f031k6_millis - last_ms < COIN_FRAME_MS)
    return false;
  last_ms = nucleo_f031k6_millis;

  if (++s_coin_frame == COIN_FRAMES)
    s_coin_frame = 0;
  draw_coin(cx, cy);
  return true;
}

static void s_draw_sparks(uint16_t colour) {
  static const int8_t dir[SPARK_DIRS][2] = {{1, 0}, {-1, 0}, {0, 1},  {0, -1},
                                            {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
  int distance = SPARK_START + s_spark_step * SPARK_SPACING;

  for (uint8_t i = 0; i < SPARK_DIRS; i++)
    fill_rect(s_spark_x + dir[i][0] * distance,
              s_spark_y + dir[i][1] * distance, SPARK_SIZE, SPARK_SIZE, colour);
}

void start_sparkle(uint8_t cx, uint8_t cy) {
  s_spark_x = cx;
  s_spark_y = cy;
  s_spark_step = 0;
  s_sparkling = true;
  s_spark_ms = nucleo_f031k6_millis;
  s_draw_sparks(COLOUR_GOLD);
}

bool step_sparkle(void) {
  if (!s_sparkling || nucleo_f031k6_millis - s_spark_ms < SPARK_STEP_MS)
    return false;
  s_spark_ms = nucleo_f031k6_millis;

  s_draw_sparks(COLOUR_BLACK);

  if (++s_spark_step == SPARK_STEPS)
    s_sparkling = false;
  else
    s_draw_sparks(s_spark_step & 1 ? COIN_SHINE : COLOUR_GOLD);

  return true;
}

void stop_sparkle(void) { s_sparkling = false; }