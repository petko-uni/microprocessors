/**
 * @file: display.c
 * @desc: Display system implementation - ST7735S LCD graphics rendering
 * @auth: James Farrelly (C24402114)
 */

#include <stdint.h>
#include <stdlib.h>

#include <stm32f031x6.h>

#include <nucleo_f031k6/common.h>

#include <debug.h>
#include <display.h>
#include <images_data.h>
#include <st7735s.h>


//================================ DRAWING

static void s_open_aperture(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) {
  st7735s_caset(x1, x2);
  st7735s_raset(y1, y2);
}

void fill_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height,
               uint16_t colour) {
  if (width == 0 || height == 0 || x >= SCREEN_W || y >= SCREEN_H)
    return;

  if (width > SCREEN_W - x)
    width = SCREEN_W - x;
  if (height > SCREEN_H - y)
    height = SCREEN_H - y;

  s_open_aperture(x, y, x + width - 1, y + height - 1);
  st7735s_ramwr();
  st7735s_bufw_beg();
  st7735s_bufw16(colour, (uint32_t)width * height);
  st7735s_bufw_end();
}

void put_pixel(uint8_t x, uint8_t y, uint16_t colour) {
  s_open_aperture(x, y, x, y);

  st7735s_ramwr();

  st7735s_bufw_beg();
  st7735s_bufw16(colour, 1);
  st7735s_bufw_end();
}

void put_image(uint8_t x, uint8_t y, uint8_t width, uint8_t height,
               const uint16_t *rows, uint8_t orientation) {
  s_open_aperture(x, y, x + width - 1, y + height - 1);
  st7735s_ramwr();
  st7735s_bufw_beg();

  for (int row = 0; row < height; row++) {
    int srcY = (orientation & ORIENTATION_VERTICAL) ? height - 1 - row : row;

    for (int col = 0; col < width; col++) {
      int srcX = (orientation & ORIENTATION_HORIZONTAL) ? width - 1 - col : col;
      st7735s_bufw16(IMG_pixel(rows, srcX, srcY), 1);
    }
  }

  st7735s_bufw_end();
}

void draw_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t colour) {
  fill_rect(x, y, w + 1, 1, colour);     /* top */
  fill_rect(x, y + h, w + 1, 1, colour); /* bottom */
  fill_rect(x, y, 1, h + 1, colour);     /* left */
  fill_rect(x + w, y, 1, h + 1, colour); /* right */
}

void fill_circle(uint8_t x0, uint8_t y0, uint8_t radius, uint16_t colour) {
  if (radius == 0)
    return;

  /* don't draw even partially off-screen circles */
  if (radius > x0 || radius > y0)
    return;
  if (x0 + radius > SCREEN_W || y0 + radius > SCREEN_H)
    return;

  int32_t r = radius - 1;
  int32_t limit = r * r + r; /* + r gives a rounder edge */
  int32_t x = r;             /* half-width of the current band */
  int32_t start = 0;         /* first row of the current band */

  for (int32_t y = 0; y <= r; y++) {
    /* find the half-width of the next row */
    int32_t next = x;
    while (next >= 0 && next * next + (y + 1) * (y + 1) > limit)
      next--;

    if (next == x && y < r)
      continue; /* same width, keep growing the band */

    if (start == 0) {
      /* centre band covers both halves */
      fill_rect(x0 - x, y0 - y, 2 * x + 1, 2 * y + 1, colour);
    } else {
      fill_rect(x0 - x, y0 - y, 2 * x + 1, y - start + 1, colour);
      fill_rect(x0 - x, y0 + start, 2 * x + 1, y - start + 1, colour);
    }

    start = y + 1;
    x = next;
  }
}

void init_display() {
  DBG_INFO("Initializing display...");

  init_st7735s();

  DBG_TRACE("Filling screen with black...");

  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);
}