/**
 * @file: text.c
 * @desc: Text drawing, fonts and text styles
 * @auth: James Farrelly (C24402114)
 */

#include <stdint.h>
#include <stdlib.h>

#include <display.h>
#include <font5x7.h>
#include <game_config.h>
#include <st7735s.h>
#include <util.h>

#define CHAR_GAP 2

static const uint8_t s_font[] = {
#include "font_main.inc"
};

/* turns rows, as drawn, into the column bytes the drawing code wants */
#define COLUMN(n, a, b, c, d, e, f, g)                                         \
  (((a) >> (n) & 1) | ((b) >> (n) & 1) << 1 | ((c) >> (n) & 1) << 2 |          \
   ((d) >> (n) & 1) << 3 | ((e) >> (n) & 1) << 4 | ((f) >> (n) & 1) << 5 |     \
   ((g) >> (n) & 1) << 6)
#define GLYPH(...)                                                             \
  COLUMN(4, __VA_ARGS__), COLUMN(3, __VA_ARGS__), COLUMN(2, __VA_ARGS__),      \
      COLUMN(1, __VA_ARGS__), COLUMN(0, __VA_ARGS__)

static const uint8_t s_digits[] = {
#include "font_digits.inc"
};

static const uint8_t s_heavy[] = {
#include "font_heavy.inc"
};

static uint8_t s_style = TEXT_PLAIN;

void set_text_style(uint8_t style) { s_style = style; }

static const uint8_t *s_glyph(char c) {
#if !FONT_LOWERCASE
  if (c >= 'a' && c <= 'z')
    c -= 'a' - 'A';
#endif
  if ((s_style & TEXT_DIGITS) && c >= '0' && c <= '9')
    return &s_digits[FONT_WIDTH * (c - '0')];

  if (s_style & TEXT_HEAVY) {
    char capital = c >= 'a' && c <= 'z' ? c - ('a' - 'A') : c;

    for (uint8_t i = 0; i < sizeof(HEAVY_LETTERS) - 1; i++)
      if (HEAVY_LETTERS[i] == capital)
        return &s_heavy[FONT_WIDTH * i];
  }

  if (c < ' ' || c >= ' ' + (int)(sizeof(s_font) / FONT_WIDTH))
    c = '?';

  return &s_font[FONT_WIDTH * (c - ' ')];
}

/* half brightness. Colours are byte swapped, ready to send to the screen */
static uint16_t s_shade(uint16_t colour) {
  return __builtin_bswap16((__builtin_bswap16(colour) >> 1) & 0x7BEF);
}

static void s_draw_char(char c, uint8_t scale, uint8_t x, uint8_t y,
                        uint16_t fgColour, uint16_t bgColour) {
  const uint8_t *glyph = s_glyph(c);
  uint8_t w = FONT_WIDTH * scale;
  uint8_t h = FONT_HEIGHT * scale;
  uint8_t slant = (s_style & TEXT_SLANT) ? 1 : 0;
  uint16_t lower = (s_style & TEXT_TWO_TONE) ? s_shade(fgColour) : fgColour;

  uint8_t columns[FONT_WIDTH];
  for (uint8_t i = 0; i < FONT_WIDTH; i++) {
    columns[i] = glyph[i];
    if ((s_style & TEXT_BOLD) && i)
      columns[i] |= glyph[i - 1];
  }

  st7735s_caset(x, x + w + slant - 1);
  st7735s_raset(y, y + h - 1);
  st7735s_ramwr();
  st7735s_bufw_beg();

  for (uint8_t py = 0; py < h; py++) {
    uint8_t mask = 1 << ((unsigned)py / scale);
    uint8_t top = py < h / 2;
    uint8_t shift = top ? slant : 0;

    for (uint8_t px = 0; px < w + slant; px++) {
      uint8_t column = px - shift; /* wraps to a big number left of the glyph */
      uint16_t colour = bgColour;

      if (column < w && (columns[(unsigned)column / scale] & mask))
        colour = top ? fgColour : lower;

      st7735s_bufw16(colour, 1);
    }
  }

  st7735s_bufw_end();
}

void print_text(const char *text, uint8_t len, uint8_t scale, uint8_t x,
                uint8_t y, uint16_t fgColour, uint16_t bgColour) {
  if (scale == 0)
    scale = 1;
  if (len == 0)
    len = strlen_custom(text);
  if (len == 0)
    return;

  uint8_t w = FONT_WIDTH * scale;

  if (fgColour == bgColour) {
    fill_rect(x, y, len * (w + CHAR_GAP) - CHAR_GAP, FONT_HEIGHT * scale,
              fgColour);
    return;
  }

  for (uint8_t i = 0; i < len; i++, x += w + CHAR_GAP) {
    if (x + w > SCREEN_W)
      break;

    s_draw_char(text[i], scale, x, y, fgColour, bgColour);
  }
}

void print_title(const char *text, uint8_t len, uint8_t scale, uint8_t x,
                 uint8_t y, uint16_t fgColour, uint16_t bgColour) {
  set_text_style(TITLE_STYLE);
  print_text(text, len, scale, x, y, fgColour, bgColour);
  set_text_style(TEXT_PLAIN);
}

void print_number(uint16_t number, uint8_t scale, uint8_t x, uint8_t y,
                  uint16_t fgColour, uint16_t bgColour) {
  char buf[6];
  itoa(number, buf, 10);

  print_text(buf, 0, scale, x, y, fgColour, bgColour);
}
