/**
 * @file: scenes/game_scene.c
 * @desc: Game scene implementation - main gameplay scene
 * @auth: James Farrelly (C24402114)
 */

#include <display.h>

#include <backdrop.h>
#include <character.h>
#include <end_screen.h>
#include <scenes/menu_scene.h>
#include <enemy.h>
#include <infobox.h>
#include <nucleo_f031k6/clock.h>
#include <rooms.h>
#include <status.h>
#include <strings.h>

#include <music.h>
#include <music_tracks.h>
#include <notes.h>

#include <scenes.h>
#include <scenes/game_scene.h>
#include <game_config.h>

#define NUM_OPTIONS_PAUSE (sizeof(s_pause_options) / sizeof(char *))

#define PAUSE_TITLE_Y 14
#define PAUSE_LINE_Y 34
#define PAUSE_OPTION_Y(i) (50 + (i) * 15) /* five have to fit */
#define PAUSE_BAR_X 8
#define PAUSE_BAR_W 112
#define PAUSE_BAR_H 15

#define PAUSE_PILLAR_W 6
#define PAUSE_PILLAR_H 126
#define PAUSE_TORCH_LEFT_X 12
#define PAUSE_TORCH_RIGHT_X 109
#define PAUSE_TORCH_Y 8

#define GAME_STATE_RUNNING 0x0
#define GAME_STATE_PAUSED 0x1
#define GAME_STATE_STATUS_SCREEN 0x2
#define GAME_STATE_MAP 0x3

#define PAUSE_OPTION_RESUME 0x0
#define PAUSE_OPTION_MAP 0x1 /* only listed once the map is found */
#define PAUSE_OPTION_MUTE 0x2
#define PAUSE_OPTION_RESTART 0x3
#define PAUSE_OPTION_HOME_MENU 0x4

static const char *s_pause_options[] = {STR_PAUSE_OPTION_RESUME,
                                        STR_PAUSE_OPTION_MAP,
                                        STR_PAUSE_OPTION_MUTE,
                                        STR_PAUSE_OPTION_RESTART,
                                        STR_PAUSE_OPTION_HOME_MENU};
static const uint8_t s_pause_option_sizes[] = {STR_PAUSE_OPTION_RESUME_LEN,
                                               STR_PAUSE_OPTION_MAP_LEN,
                                               STR_PAUSE_OPTION_MUTE_LEN,
                                               STR_PAUSE_OPTION_RESTART_LEN,
                                               STR_PAUSE_OPTION_HOME_MENU_LEN};
static const uint16_t s_pause_option_colours[] = {COLOUR_LIME, COLOUR_CYAN,
                                                  COLOUR_SILVER,
                                                  COLOUR_YELLOW, COLOUR_RED};

SCENE_GET_DEF(game);
static uint8_t s_state = GAME_STATE_RUNNING;
static uint8_t s_selected_option = 0; /* position in the list */
static uint8_t s_code;                /* Left and Right presses, as bits */
static uint32_t s_stopped_ms = 0;     /* when play was interrupted */
static bool s_map_from_pause = false;

static uint8_t s_pause_count(void) {
  return has_map() ? NUM_OPTIONS_PAUSE : NUM_OPTIONS_PAUSE - 1;
}

/* the option at a position, skipping the map until it is found */
static uint8_t s_pause_option_at(uint8_t i) {
  return !has_map() && i >= PAUSE_OPTION_MAP ? i + 1 : i;
}

static void s_reset_all_states(void) {
  init_character();
  init_rooms();
  init_infobox();
}

static void s_render_game_state(void) {
  render_current_room();
  render_enemies();
  render_character();
  render_infobox();
}

static void s_draw_pause_option(uint8_t i) {
  bool selected = (i == s_selected_option);
  uint8_t option = s_pause_option_at(i);
  uint16_t colour = s_pause_option_colours[option];
  uint16_t bg = selected ? colour : COLOUR_BLACK;
  uint8_t len = s_pause_option_sizes[option];
  const char *text = s_pause_options[option];
  if (option == PAUSE_OPTION_MUTE && music_muted()) {
    text = STR_PAUSE_OPTION_UNMUTE;
    len = STR_PAUSE_OPTION_UNMUTE_LEN;
  }

  fill_rect(PAUSE_BAR_X, PAUSE_OPTION_Y(i) - 1, PAUSE_BAR_W, PAUSE_BAR_H, bg);
  print_text(text, len, 2, CENTER_X(len, 2), PAUSE_OPTION_Y(i),
             selected ? COLOUR_BLACK : colour, bg);
}

static void SCENE_F(game, s_render_pause_menu)(void) {
  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);

  draw_bricks(0, 0, PAUSE_PILLAR_W, PAUSE_PILLAR_H);
  draw_bricks(SCREEN_W - PAUSE_PILLAR_W, 0, PAUSE_PILLAR_W, PAUSE_PILLAR_H);
  draw_torches(PAUSE_TORCH_LEFT_X, PAUSE_TORCH_RIGHT_X, PAUSE_TORCH_Y);

  print_title(STRING(PAUSE_TITLE), 2, CENTER_X(STR_PAUSE_TITLE_LEN, 2),
             PAUSE_TITLE_Y, COLOUR_WHITE, COLOUR_BLACK);
  fill_rect(PAUSE_BAR_X, PAUSE_LINE_Y, PAUSE_BAR_W, 1, COLOUR_WHITE);

  const char *goal = has_key() ? "Find the exit" : "Find the key";
  uint8_t len = has_key() ? 13 : 12;
  print_text(goal, len, 1, CENTER_X(len, 1), 40, COLOUR_SILVER, COLOUR_BLACK);

  for (uint8_t i = 0; i < s_pause_count(); i++)
    s_draw_pause_option(i);

  render_infobox(); /* current coins and time */
}

static void s_open_map(bool from_pause) {
  s_map_from_pause = from_pause;
  s_state = GAME_STATE_MAP;

  play_music(get_map_music());
  draw_full_map();
  show_message(STR_MAP_CLOSE, COLOUR_SILVER);
}

static void s_resume_play(void) {
  s_state = GAME_STATE_RUNNING;

  resume_infobox();
  resume_enemies(nucleo_f031k6_millis - s_stopped_ms);
  clear_message();
  s_render_game_state();
  play_music(get_game_music());
}

static void s_close_map(void) {
  play_sound_effect(SELECT_SOUND_NOTE, SELECT_SOUND_MS);

  if (s_map_from_pause) {
    stop_music();
    s_state = GAME_STATE_PAUSED;
    clear_message();
    SCENE_F(game, s_render_pause_menu)();
  } else
    s_resume_play();
}

static void SCENE_F(game, on_change)(void) {
  fill_rect(0, 0, SCREEN_W, SCREEN_H, COLOUR_BLACK);

  s_reset_all_states();
  s_state = GAME_STATE_RUNNING;

  play_music(get_game_music());

  s_render_game_state();
}

static void SCENE_F(game, s_on_click_pause_menu)() {
  play_sound_effect(SELECT_SOUND_NOTE, SELECT_SOUND_MS);

  switch (s_pause_option_at(s_selected_option)) {
  case PAUSE_OPTION_RESUME:
    s_resume_play();

    break;
  case PAUSE_OPTION_MAP:
    s_open_map(true);
    break;
  case PAUSE_OPTION_MUTE:
    toggle_mute();
    s_draw_pause_option(s_selected_option);
    break;
  case PAUSE_OPTION_RESTART:
    s_reset_all_states();
    s_state = GAME_STATE_RUNNING;

    s_render_game_state();
    play_music(get_game_music());

    break;
  case PAUSE_OPTION_HOME_MENU:
    change_scene(SCENE(menu));

    s_state = GAME_STATE_RUNNING;

    break;
  }
}

static void SCENE_F(game, step)(const input_status *const input) {
  switch (s_state) {
  case GAME_STATE_RUNNING:
    if (input->trigger & BUTTON_ENTER) {
      stop_music();
      submit_endless_score();
      play_sound_effect(START_SOUND_NOTE, START_SOUND_MS);

      s_selected_option = 0;
      s_code = 1; /* the leading 1 marks where the presses start */
      s_stopped_ms = nucleo_f031k6_millis;
      s_state = GAME_STATE_PAUSED;
      SCENE_F(game, s_render_pause_menu)();

      break;
    }

    uint8_t running_status = get_running_status();
    if (get_lives() == 0)
      running_status = RUNNING_STATUS_LOSS;

    switch (running_status) {
    case RUNNING_STATUS_RUN:
      step_rooms();
      step_character(input);
      step_enemies();
      animate_room();
      step_infobox();

      if (take_map_request()) {
        s_stopped_ms = nucleo_f031k6_millis;
        s_open_map(false);
      }

      break;
    default:
      s_state = GAME_STATE_STATUS_SCREEN;
      draw_end_screen(running_status == RUNNING_STATUS_WIN);
      submit_endless_score();

      if (running_status == RUNNING_STATUS_WIN)
        play_music(get_victory_music());
      else
        play_music(get_defeat_music());

      break;
    }

    break;
  case GAME_STATE_PAUSED: {
    step_torches();

    uint8_t previous = s_selected_option;

    if (input->trigger & (BUTTON_LEFT | BUTTON_RIGHT)) {
      s_code = (s_code << 1) | !!(input->trigger & BUTTON_RIGHT);
      if ((s_code & 0x1f) == 0x15) /* Left, Right, Left, Right */
        play_music(get_secret_music());
    }

    if (step_options(input, s_pause_count(), &s_selected_option)) {
      s_draw_pause_option(previous);
      s_draw_pause_option(s_selected_option);
    }

    if (input->trigger & BUTTON_ENTER)
      SCENE_F(game, s_on_click_pause_menu)();

    break;
  }

  case GAME_STATE_MAP:
    if (input->trigger & BUTTON_ENTER)
      s_close_map();

    break;

  case GAME_STATE_STATUS_SCREEN:
    switch (step_end_screen(input)) {
    case END_NEXT:
      set_up_mode(get_mode() + 1);
      /* fall through */
    case END_RESTART:
      play_sound_effect(START_SOUND_NOTE, START_SOUND_MS);
      SCENE_F(game, on_change)(); /* already the current scene */
      break;
    case END_HOME:
      play_sound_effect(SELECT_SOUND_NOTE, SELECT_SOUND_MS);
      change_scene(SCENE(menu));
      s_state = GAME_STATE_RUNNING;
      break;
    default:
      break;
    }

    break;
  }
}
