/* src/scenes/game_scene.c, plus god mode's way in and out */
#include <scenes/game_scene.c>

#include <god.h>

scene *god_current_scene(void);

bool god_can_open(void) {
  return god_current_scene() == SCENE(game) && s_state == GAME_STATE_RUNNING;
}

void god_redraw(uint32_t paused_ms) {
  resume_infobox();
  resume_enemies(paused_ms);
  clear_message();
  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);
  s_render_game_state();
  play_music(get_game_music()); /* the floor may have changed */
}
