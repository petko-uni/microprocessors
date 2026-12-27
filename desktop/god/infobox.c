/* src/infobox.c, plus editing coins and time */
#include <infobox.h>

#define step_infobox shipped_step_infobox
#include <infobox.c>
#undef step_infobox

#include <god.h>

void step_infobox(void) {
  if (god_freeze_time)
    resume_infobox(); /* no time has passed */
  shipped_step_infobox();
}

int god_coins(void) { return s_infobox_coins_count; }

void god_set_coins(int coins) {
  s_infobox_coins_count = coins < 0 ? 0 : coins > 255 ? 255 : coins;
}

int god_time(void) { return s_infobox_time == 0 ? -1 : s_infobox_time_tick; }

void god_set_time(int seconds) {
  if (s_infobox_time == 0)
    return; /* Endless has no timer */

  s_infobox_time_tick = seconds < 1 ? 1 : seconds > 999 ? 999 : seconds;
  set_music_tempo_by_time(s_infobox_time_tick);
}
