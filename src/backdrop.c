#include <nucleo_f031k6/clock.h>

#include <backdrop.h>
#include <display.h>
#include <rand.h>
#include <game_config.h>

/* byte-swapped BGR565 */
#define SWAP16(v) (uint16_t)(((v) << 8) | ((v) >> 8))
#define RGB(r, g, b)                                                           \
  SWAP16((uint16_t)((((b) >> 3) << 11) | (((g) >> 2) << 5) | ((r) >> 3)))

/* brickwork, in pixels */
#define BRICK_W 11
#define BRICK_H 5
#define JOINT_W 1
#define BRICK_PITCH_X (BRICK_W + JOINT_W)
#define BRICK_PITCH_Y (BRICK_H + JOINT_W)
#define BRICK_SHIFT (BRICK_PITCH_X / 2) /* offset of every other course */

/* torches */
#define NUM_TORCHES 2
#define FLAME_FRAMES 3
#define FLAME_ROWS 9
#define FLAME_W 7
#define FLAME_HALF_W (FLAME_W / 2)
#define HANDLE_X 2
#define HANDLE_W 3
#define HANDLE_H 8
#define BRACKET_Y 1 /* below the top of the handle */
#define BRACKET_H 2

static uint8_t s_torch_x[NUM_TORCHES], s_torch_y, s_torch_count;

void draw_bricks(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
  fill_rect(x, y, w, h, MORTAR_COLOUR);

  for (int cy = 0, course = 0; cy < h; cy += BRICK_PITCH_Y, course++) {
    int bh = h - cy < BRICK_H ? h - cy : BRICK_H;

    /* every other course is shifted */
    for (int bx = (course & 1) ? -BRICK_SHIFT : 0; bx < w;
         bx += BRICK_PITCH_X) {
      int start = bx < 0 ? 0 : bx;
      int end = bx + BRICK_W > w ? w : bx + BRICK_W;

      fill_rect(x + start, y + cy, end - start, bh, BRICK_COLOUR);
    }
  }
}

/* each row is painted edge to edge, so there's no clear and no blinking */
static void s_draw_flame(uint8_t x, uint8_t y, uint8_t frame) {
  /* half-width of each row, -1 = empty */
  static const int8_t shape[FLAME_FRAMES][FLAME_ROWS] = {
      {-1, 0, 0, 1, 2, 2, 3, 2, 1},
      {0, 0, 1, 1, 2, 3, 3, 2, 1},
      {-1, -1, 0, 1, 1, 2, 3, 3, 1}};
  static const int8_t core[FLAME_ROWS] = {-1, -1, -1, -1, 0, 1, 1, 1, 0};

  for (uint8_t row = 0; row < FLAME_ROWS; row++) {
    int h = shape[frame][row];

    if (h < 0) {
      fill_rect(x, y + row, FLAME_W, 1, COLOUR_BLACK);
      continue;
    }

    fill_rect(x, y + row, FLAME_HALF_W - h, 1, COLOUR_BLACK);
    fill_rect(x + FLAME_HALF_W - h, y + row, 2 * h + 1, 1, FLAME_COLOUR);
    fill_rect(x + FLAME_HALF_W + 1 + h, y + row, FLAME_HALF_W - h, 1,
              COLOUR_BLACK);

    if (core[row] >= 0)
      fill_rect(x + FLAME_HALF_W - core[row], y + row, 2 * core[row] + 1, 1,
                CORE_COLOUR);
  }
}

void draw_torches(uint8_t left_x, uint8_t right_x, uint8_t y) {
  s_torch_x[0] = left_x;
  s_torch_x[1] = right_x;
  s_torch_y = y;
  s_torch_count = right_x == NO_TORCH ? 1 : NUM_TORCHES;

  for (uint8_t i = 0; i < s_torch_count; i++) {
    uint8_t x = s_torch_x[i];

    fill_rect(x, y + FLAME_ROWS, FLAME_W, HANDLE_H, COLOUR_BLACK);
    fill_rect(x + HANDLE_X, y + FLAME_ROWS, HANDLE_W, HANDLE_H, WOOD_COLOUR);
    fill_rect(x, y + FLAME_ROWS + BRACKET_Y, FLAME_W, BRACKET_H, IRON_COLOUR);
    s_draw_flame(x, y, i);
  }
}

void step_torches(void) {
  static uint32_t last_ms = 0;

  if (nucleo_f031k6_millis - last_ms < TORCH_INTERVAL_MS)
    return;
  last_ms = nucleo_f031k6_millis;

  for (uint8_t i = 0; i < s_torch_count; i++)
    s_draw_flame(s_torch_x[i], s_torch_y, sys_rand(0, FLAME_FRAMES));
}