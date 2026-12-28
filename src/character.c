/**
 * @file: character.c
 * @desc: Character system implementation - sprite animation and movement
 * @auth: James Farrelly (C24402114)
 */

#include <stdlib.h>

#include <nucleo_f031k6/clock.h>

#include <display.h>
#include <images_data.h>
#include <io.h>
#include <items.h>
#include <room_types.h>
#include <rooms.h>
#include <util.h>

#include <character.h>
#include <game_config.h>

#define SET_CHAR_IMG(img)                                                      \
  do {                                                                         \
    if (s_char.img_data != IMG_##img##_rows) {                                 \
      s_char.width = IMG_##img##_width;                                        \
      s_char.height = IMG_##img##_height;                                      \
      s_char.img_data = IMG_##img##_rows;                                      \
    }                                                                          \
  } while (0)

static character s_char;

character *get_character(void) { return &s_char; }

/*
 * The sprite's empty pixels show whatever is on the floor behind it. Nothing
 * can be read back from the screen (and there's no RAM for a copy), so the
 * room is asked what belongs at each pixel.
 */
#define LEAVE (-1) /* a pixel that needn't be drawn */

static int32_t s_pixel(uint8_t x, uint8_t y, bool vacated) {
  /* wraps round to a big number when left of or above the sprite */
  uint8_t col = x - s_char.x, row = y - s_char.y;

  if (col < s_char.width && row < s_char.height) {
    if (vacated)
      return LEAVE; /* already drawn with the sprite */

    if (s_char.orientation & ORIENTATION_HORIZONTAL)
      col = s_char.width - 1 - col;
    if (s_char.orientation & ORIENTATION_VERTICAL)
      row = s_char.height - 1 - row;

    uint16_t colour = IMG_pixel(s_char.img_data, col, row);
    if (colour != COLOUR_BLACK)
      return colour;
  }

  return floor_colour(x, y);
}

/* a sprite sized box, in runs of one colour to keep SPI traffic down */
static void s_paint(uint8_t left, uint8_t top, bool vacated) {
  for (uint8_t y = top; y < top + s_char.height; y++) {
    uint8_t start = left;
    int32_t colour = s_pixel(left, y, vacated);

    for (uint8_t x = left + 1; x <= left + s_char.width; x++) {
      bool more = x < left + s_char.width;
      int32_t next = more ? s_pixel(x, y, vacated) : LEAVE;
      if (more && next == colour)
        continue;

      if (colour != LEAVE)
        fill_rect(start, y, x - start, 1, colour);
      start = x;
      colour = next;
    }
  }
}

/* each pixel is written once, so nothing flickers */
void render_character(void) {
  s_paint(s_char.x, s_char.y, false);

  if (s_char.x != s_char.oldx || s_char.y != s_char.oldy)
    s_paint(s_char.oldx, s_char.oldy, true); /* what it has moved off */
}

void init_character(void) {
  SET_CHAR_IMG(char_front);

  s_char.orientation = 0;
  s_char.x = PLAYER_START_X;
  s_char.y = PLAYER_START_Y;
  s_char.oldx = s_char.x;
  s_char.oldy = s_char.y;
}

#define HORIZONTAL (BUTTON_LEFT | BUTTON_RIGHT)
#define VERTICAL (BUTTON_UP | BUTTON_DOWN)

/* -1, 0 or 1. With both held, the one pressed last wins */
static int8_t s_axis(uint8_t held, uint8_t latest, uint8_t pair,
                     uint8_t negative, uint8_t positive) {
  held &= pair;
  if (held == pair)
    held = latest;

  return (held == positive) - (held == negative);
}

/* one pixel along one axis, if nothing is in the way */
static bool s_try_move(int8_t dx, int8_t dy) {
  int x = s_char.x + dx, y = s_char.y + dy;

  if ((!dx && !dy) || x < 0 || x > SCREEN_W - s_char.width || y < 0 ||
      y > SCREEN_H - s_char.height)
    return false;

  uint8_t oldx = s_char.x, oldy = s_char.y;
  s_char.x = x, s_char.y = y;

  if (colliding_with_walls(&s_char)) {
    s_char.x = oldx, s_char.y = oldy;
    return false;
  }

  return true;
}

void step_character(const input_status *const input) {
  static uint8_t anim_frm = 0, step_count = 0;
  static uint8_t latest_h = 0, latest_v = 0; /* newest press on each axis */
  static bool moving = false, side_on = false, down = true, diagonal = false;
  static uint32_t last_move_ms = 0;

  /* remember presses now, as most loops return before moving */
  if (input->trigger & HORIZONTAL)
    latest_h = input->trigger & HORIZONTAL;
  if (input->trigger & VERTICAL)
    latest_v = input->trigger & VERTICAL;

  uint32_t now = nucleo_f031k6_millis;
  uint16_t interval =
      room_move_interval(item_move_interval(PLAYER_MOVE_MS));
  if (diagonal) /* about 1.4 times as far, so take about as much longer */
    interval += (interval * 3) >> 3;

  if (now - last_move_ms < interval)
    return;

  last_move_ms = now; /* no burst of catch-up steps after a pause */

  if (++step_count >= PLAYER_STEPS_PER_FRAME) {
    step_count = 0;
    anim_frm = (anim_frm + 1) & 3;
  }

  s_char.oldx = s_char.x, s_char.oldy = s_char.y;

  int8_t dx = s_axis(input->held, latest_h, HORIZONTAL, BUTTON_LEFT,
                     BUTTON_RIGHT);
  int8_t dy =
      s_axis(input->held, latest_v, VERTICAL, BUTTON_UP, BUTTON_DOWN);

  /* each axis on its own, so you slide along a wall */
  bool hmoved = s_try_move(dx, 0);
  bool vmoved = s_try_move(0, dy);
  diagonal = hmoved && vmoved;

  if (dx || dy) {
    bool stepping = (hmoved || vmoved) && (anim_frm & 1);

    /* side on if going sideways, or only pushing that way into a wall */
    side_on = hmoved || (!vmoved && dx);
    down = dy > 0;
    moving = true;

    if (side_on) {
      s_char.orientation = dx < 0 ? ORIENTATION_HORIZONTAL : 0;
      if (stepping)
        SET_CHAR_IMG(char_right_mov);
      else
        SET_CHAR_IMG(char_right);
    } else {
      /* mirror for the other foot */
      s_char.orientation = anim_frm & 2 ? ORIENTATION_HORIZONTAL : 0;
      if (down) {
        if (stepping)
          SET_CHAR_IMG(char_front_mov);
        else
          SET_CHAR_IMG(char_front);
      } else {
        if (stepping)
          SET_CHAR_IMG(char_back_mov);
        else
          SET_CHAR_IMG(char_back);
      }
    }
  } else if (moving) { /* let go: stand still, facing the same way */
    if (side_on)
      SET_CHAR_IMG(char_right);
    else if (down)
      SET_CHAR_IMG(char_front);
    else
      SET_CHAR_IMG(char_back);

    moving = false;
  }

  render_character();
}
