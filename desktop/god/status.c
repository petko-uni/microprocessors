/* src/status.c, with "{SETTING}" filled into messages */
#include <string.h>

#include <display.h>

#include <god.h>

#define strlen god_strlen
#define print_text god_print_text
#include <status.c>
#undef strlen
#undef print_text

void god_set_lives(int lives) {
  s_lives = lives < 1 ? 1 : lives > MAX_LIVES ? MAX_LIVES : lives;
  draw_lives();
}
