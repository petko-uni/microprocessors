/**
 * @file: character.c
 * @desc: Character system implementation - sprite animation and movement
 * @auth: James Farrelly (C24402114)
 */

#include <stdlib.h>

#include <nucleo_f031k6/clock.h>

#include <debug.h>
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

void render_character(void) {
  int dx = s_char.x - s_char.oldx;
  int dy = s_char.y - s_char.oldy;
  int w = s_char.width, h = s_char.height;

  if (abs(dx) >= w || abs(dy) >= h) {
    fill_rect(s_char.oldx, s_char.oldy, w, h, COLOUR_BLACK);
  } else {
    if (dx)
      fill_rect(dx > 0 ? s_char.oldx : s_char.x + w, s_char.oldy, abs(dx), h,
                COLOUR_BLACK);
    if (dy)
      fill_rect(s_char.oldx, dy > 0 ? s_char.oldy : s_char.y + h, w, abs(dy),
                COLOUR_BLACK);
  }

  put_image(s_char.x, s_char.y, s_char.width, s_char.height, s_char.img_data,
            s_char.orientation);
}

void init_character(void) {
  DBG_INFO("Initializing character at position (" CONFIG_TEXT(PLAYER_START_X) ", " CONFIG_TEXT(PLAYER_START_Y) ")");
  SET_CHAR_IMG(char_front);

  s_char.orientation = 0;
  s_char.x = PLAYER_START_X;
  s_char.y = PLAYER_START_Y;
  s_char.oldx = s_char.x;
  s_char.oldy = s_char.y;
}

void step_character(const input_status *const input) {
  static uint8_t anim_frm = 0, step_count = 0;
  static bool moving = false;
  static uint8_t hdirection = 0, vdirection = 0, zdirection = 0;
  static uint32_t last_move_ms = 0;

  uint32_t now = nucleo_f031k6_millis;

  if (now - last_move_ms < room_move_interval(item_move_interval(PLAYER_MOVE_MS)))
    return;

  last_move_ms = now; /* no burst of catch-up steps after a pause */

  if (++step_count >= PLAYER_STEPS_PER_FRAME) {
    step_count = 0;
    anim_frm = (anim_frm + 1) & 3;
  }

  s_char.oldx = s_char.x, s_char.oldy = s_char.y;

  bool hmoved = false, vmoved = false;

  if (input->held & BUTTON_RIGHT) {
    if (s_char.x < SCREEN_W - s_char.width) {
      zdirection = 0;
      hdirection = 1;

      s_char.x++;
      hmoved = true;
      s_char.orientation &= ~ORIENTATION_VERTICAL; // VERTICAL_ORIENTATION_DOWN
      s_char.orientation &=
          ~ORIENTATION_HORIZONTAL; // HORIZONAL_ORIENTATION_LEFT

      moving = true;
    }
  } else if (input->held & BUTTON_LEFT) {
    if (s_char.x > 0) {
      zdirection = 0;
      hdirection = 0;

      s_char.x--;
      hmoved = true;
      s_char.orientation &= ~ORIENTATION_VERTICAL; // VERTICAL_ORIENTATION_DOWN
      s_char.orientation |=
          ORIENTATION_HORIZONTAL; // HORIZONAL_ORIENTATION_RIGHT

      moving = true;
    }
  } else if (input->held & BUTTON_DOWN) {
    if (s_char.y < SCREEN_H - s_char.height) {
      vdirection = 1;
      zdirection = 1;

      s_char.y++;
      vmoved = true;
      if (anim_frm & 2) /* mirror for the other foot */
        s_char.orientation |= ORIENTATION_HORIZONTAL;
      else
        s_char.orientation &= ~ORIENTATION_HORIZONTAL;
      s_char.orientation &= ~ORIENTATION_VERTICAL; // VERTICAL_ORIENTATION_DOWN

      moving = true;
    }
  } else if (input->held & BUTTON_UP) {
    if (s_char.y > 0) {
      vdirection = 0;
      zdirection = 1;

      s_char.y--;
      vmoved = true;
      if (anim_frm & 2) /* mirror for the other foot */
        s_char.orientation |= ORIENTATION_HORIZONTAL;
      else
        s_char.orientation &= ~ORIENTATION_HORIZONTAL;
      s_char.orientation &= ~ORIENTATION_VERTICAL; // VERTICAL_ORIENTATION_DOWN

      moving = true;
    }
  }

  if (!any_movement_input(input) && moving) {
    if (zdirection) {
      if (vdirection)
        SET_CHAR_IMG(char_front);
      else
        SET_CHAR_IMG(char_back);
    } else {
      SET_CHAR_IMG(char_right);
    }

    moving = false;
  }

  if (colliding_with_walls(&s_char)) {
    DBG_DEBUG("Character collision detected, reverting position");
    if (vmoved) {
      if (vdirection)
        s_char.y--;
      else
        s_char.y++;

      vmoved = false;
    }

    if (hmoved) {
      if (hdirection)
        s_char.x--;
      else
        s_char.x++;

      hmoved = false;
    }
  }

  if (vmoved || hmoved) // moved at all.
  {
    bool stepping = anim_frm & 1;

    if (hmoved) {
      if (stepping)
        SET_CHAR_IMG(char_right_mov);
      else
        SET_CHAR_IMG(char_right);
    } else if (vdirection) {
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

  render_character();
}
