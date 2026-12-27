/**
 * @file: scenes/menu_scene.c
 * @desc: Menu scene implementation - home menu and mode selection
 * @auth: James Farrelly (C24402114)
 */

#include <stdint.h>

#include <nucleo_f031k6/clock.h>

#include <backdrop.h>
#include <colours.h>
#include <display.h>
#include <enemy.h>
#include <help_screen.h>
#include <mode_fx.h>
#include <rand.h>
#include <rooms.h>
#include <util.h>

#include <images_data.h>

#include <music.h>
#include <music_tracks.h>
#include <notes.h>

#include <highscore.h>
#include <infobox.h>
#include <scenes.h>
#include <strings.h>

#include <game_config.h>
#include <scenes/menu_scene.h>

#define NUM_OPTIONS_MODE_SELECT (sizeof(s_mode_select_options) / sizeof(char *))

#define MENU_STATE_HOME_MENU 0x0
#define MENU_STATE_MODE_SELECT 0x1
#define MENU_STATE_HELP 0x2

#define TITLE_SCALE 2
#define PLAY_SCALE 2
#define BEST_SCALE 1
#define MODE_SELECT_SCALE 2
#define MODE_DESC_SCALE 1

#define PLAY_CENTER_X                                                          \
  ((PLAY_OFFSET_X) + TEXT_WIDTH(STR_MENU_PLAY_LEN, PLAY_SCALE) / 2)

#define TITLE_OFFSET_X CHARS(1) + 10
#define PLAY_OFFSET_X CHARS(2) - (FONT_WIDTH / 2) + 4

#define TITLE_TOP_OFFSET_Y 4
#define TITLE_BOTTOM_OFFSET_Y LINE_BIG(1) + TITLE_TOP_OFFSET_Y * 2
#define PLAY_OFFSET_Y LINE_BIG(5)
#define BEST_OFFSET_Y 110
#define MODE_SELECT_OPTIONS_OFFSET_Y 24

#define TITLE_INNER_W SCREEN_W - 1
#define TITLE_INNER_H LINE_BIG(2) + (TITLE_TOP_OFFSET_Y * 2) + 2

#define TITLE_INNER_DIMENSIONS TITLE_INNER_W, TITLE_INNER_H

#define MODE_SELECT_OPTION_ENDLESS 0x3
#define MODE_SELECT_OPTION_RANDOM 0x4
#define MODE_SELECT_OPTION_RETURN 0x5

#define NUM_STARS (sizeof(s_stars) / sizeof(s_stars[0]))

#define WALKER_Y 135
#define SHADOW_GAP 22 /* how far the shadow is to the hero's left */
#define SHADOW_Y (WALKER_Y + IMG_char_right_height - ENEMY_H) /* feet level */
#define WALKER_MARGIN 4
#define WALKER_MIN_X (WALKER_MARGIN + SHADOW_GAP)
#define WALKER_MAX_X (SCREEN_W - IMG_char_right_width - WALKER_MARGIN)

#define OPTION_ROW_HEIGHT 15
#define OPTION_BAR_X 20
#define OPTION_BAR_W 88
#define MARKER_W 2
#define MARKER_H 8
#define TITLE_LINE_Y 18
#define DESC_TOP_Y 115
#define DESC_BOTTOM_Y 159
#define DESC_LINE_Y(i) (119 + (i) * 9)

#define HOME_TORCH_LEFT_X 10
#define HOME_TORCH_RIGHT_X 111
#define HOME_TORCH_Y 58
#define FLOOR_Y 151
#define FLOOR_H (SCREEN_H - FLOOR_Y)

#define PILLAR_W 11
#define PILLAR_Y 22
#define PILLAR_H 91
#define MODE_TORCH_INSET 2
#define MODE_TORCH_Y 56

#define HELP_HINT_SCALE 1
#define HELP_HINT_Y 121
#define HELP_HINT_COLOUR COLOUR_SILVER

static const char *s_mode_select_options[] = {
    STR_MODE_SELECT_EASY,    STR_MODE_SELECT_MEDIUM, STR_MODE_SELECT_HARD,
    STR_MODE_SELECT_ENDLESS, STR_MODE_SELECT_RANDOM, STR_MODE_SELECT_RETURN};
static const uint8_t s_mode_select_option_sizes[] = {
    STR_MODE_SELECT_EASY_LEN,   STR_MODE_SELECT_MEDIUM_LEN,
    STR_MODE_SELECT_HARD_LEN,   STR_MODE_SELECT_ENDLESS_LEN,
    STR_MODE_SELECT_RANDOM_LEN, STR_MODE_SELECT_RETURN_LEN};
static const uint16_t s_mode_select_option_colours[] = {
    COLOUR_LIME,   COLOUR_YELLOW, COLOUR_RED,
    COLOUR_ORANGE, COLOUR_CYAN,   COLOUR_WHITE};

/* each mode's lettering */
static const uint8_t s_mode_styles[] = {
    TEXT_HEAVY,
    TEXT_HEAVY | TEXT_TWO_TONE,
    TEXT_HEAVY | TEXT_TWO_TONE | TEXT_SLANT,
    TEXT_HEAVY | TEXT_SLANT,
    TEXT_PLAIN, /* Random's changes while it is selected */
    TEXT_PLAIN};
static uint8_t s_random_style = TEXT_PLAIN;
static uint8_t s_mode = 0; /* the one being played */

CONFIG_TABLE cfg_u8 s_mode_values[3][3] = {
    /* coin chance %, time limit s, coin target */
    {EASY_COIN_PERCENT, EASY_TIME_S, EASY_COIN_TARGET},
    {MEDIUM_COIN_PERCENT, MEDIUM_TIME_S, MEDIUM_COIN_TARGET},
    {HARD_COIN_PERCENT, HARD_TIME_S, HARD_COIN_TARGET}};

SCENE_GET_DEF(menu);
static uint8_t s_state = MENU_STATE_HOME_MENU;
static uint8_t s_selected_option = 0;

typedef struct {
  const char *text;
  uint8_t len;
} desc_line_t;

static const desc_line_t s_mode_descs[NUM_OPTIONS_MODE_SELECT][2] = {
    {{STRING(DESC_LOTS_OF_COINS)}, {STRING(DESC_LOTS_OF_TIME)}},
    {{STRING(DESC_REDUCED_COINS)}, {STRING(DESC_LOTS_OF_TIME)}},
    {{STRING(DESC_REDUCED_COINS)}, {STRING(DESC_REDUCED_TIME)}},
    {{STRING(DESC_REDUCED_COINS)}, {STRING(DESC_NO_TIME_LIMIT)}},
    {{STRING(DESC_RANDOM_COINS)}, {STRING(DESC_RANDOM_TIME_LIMIT)}},
    {{STRING(DESC_RETURN_TO_MENU)}},
};

/* x, y positions in the empty parts of the home menu */
static const uint8_t s_stars[][2] = {
    {12, 44},  {47, 52},   {88, 46},  {115, 44},  {28, 63},  {72, 58},
    {8, 92},   {57, 99},   {101, 90}, {118, 104}, {34, 105}, {18, 128},
    {66, 134}, {110, 125}, {12, 124}, {91, 130},  {98, 121}, {120, 132}};

/* off -> dim -> bright -> dim */
CONFIG_TABLE uint16_t s_star_colours[] = {COLOUR_BLACK, STAR_DIM_COLOUR,
                                          COLOUR_WHITE, STAR_DIM_COLOUR};
static uint8_t s_star_phase[NUM_STARS];

static void s_render_best(void) {
  uint16_t best = highscore_get();

  /* label + one space + digits */
  uint8_t len = STR_MENU_BEST_LEN + 1 + digit_count(best);
  uint16_t floor = highscore_floor();
  if (floor) { /* then a space, "Floor", a space and the number */
    uint8_t wider = len + STR_MENU_FLOOR_LEN + 2 + digit_count(floor);
    if (TEXT_WIDTH(wider, BEST_SCALE) <= SCREEN_W)
      len = wider;
    else
      floor = 0; /* no room for it beside a very big score */
  }
  /* with the floor as well it is too wide to sit under Play */
  uint8_t x = PLAY_CENTER_X - TEXT_WIDTH(len, BEST_SCALE) / 2;
  if (floor)
    x = CENTER_X(len, BEST_SCALE);
  uint8_t value_x = x + (STR_MENU_BEST_LEN + 1) * (FONT_WIDTH * BEST_SCALE + 2);

  print_text(STRING(MENU_BEST), BEST_SCALE, x, BEST_OFFSET_Y, COLOUR_GOLD,
             COLOUR_BLACK);
  print_number(best, BEST_SCALE, value_x, BEST_OFFSET_Y, COLOUR_GOLD,
               COLOUR_BLACK);

  if (floor) {
    uint8_t pitch = FONT_WIDTH * BEST_SCALE + 2;
    uint8_t floor_x = value_x + (digit_count(best) + 1) * pitch;
    print_text(STRING(MENU_FLOOR), BEST_SCALE, floor_x, BEST_OFFSET_Y,
               COLOUR_SILVER, COLOUR_BLACK);
    print_number(floor, BEST_SCALE, floor_x + (STR_MENU_FLOOR_LEN + 1) * pitch,
                 BEST_OFFSET_Y, COLOUR_SILVER, COLOUR_BLACK);
  }
}

static void s_draw_mode_option(uint8_t i) {
  bool selected = (i == s_selected_option);
  uint16_t colour = s_mode_select_option_colours[i];
  uint8_t y = MODE_SELECT_OPTIONS_OFFSET_Y + i * OPTION_ROW_HEIGHT;
  uint8_t len = s_mode_select_option_sizes[i];

  fill_rect(OPTION_BAR_X, y - 1, OPTION_BAR_W, OPTION_ROW_HEIGHT, COLOUR_BLACK);
  if (selected) { /* a marker each side: inverted, the lettering is lost */
    fill_rect(OPTION_BAR_X, y + 3, MARKER_W, MARKER_H, COLOUR_WHITE);
    fill_rect(OPTION_BAR_X + OPTION_BAR_W - MARKER_W, y + 3, MARKER_W, MARKER_H,
              COLOUR_WHITE);
  }

  set_text_style(selected && i == MODE_SELECT_OPTION_RANDOM ? s_random_style
                                                            : s_mode_styles[i]);
  print_text(s_mode_select_options[i], len, MODE_SELECT_SCALE,
             CENTER_X(len, MODE_SELECT_SCALE), y, colour, COLOUR_BLACK);
  set_text_style(TEXT_PLAIN);
}

/* Random can't make up its mind about its lettering */
static void s_step_random_style(void) {
  static uint32_t last_ms = 0;

  if (s_selected_option != MODE_SELECT_OPTION_RANDOM ||
      nucleo_f031k6_millis - last_ms < RANDOM_STYLE_MS)
    return;
  last_ms = nucleo_f031k6_millis;

  s_random_style = sys_rand(0, 4) * TEXT_TWO_TONE; /* two-tone and slant */
  if (sys_rand(0, 2))
    s_random_style |= TEXT_HEAVY;
  s_draw_mode_option(s_selected_option);
}

static void s_render_mode_desc(void) {
  uint16_t colour = s_mode_select_option_colours[s_selected_option];

  fill_rect(0, DESC_TOP_Y, SCREEN_W, 1, colour);
  fill_rect(0, DESC_BOTTOM_Y, SCREEN_W, 1, colour);

  for (uint8_t i = 0; i < 2; i++) {
    const desc_line_t *line = &s_mode_descs[s_selected_option][i];

    fill_rect(0, DESC_LINE_Y(i), SCREEN_W, FONT_HEIGHT, COLOUR_BLACK);

    if (line->text)
      print_text(line->text, line->len, MODE_DESC_SCALE,
                 CENTER_X(line->len, MODE_DESC_SCALE), DESC_LINE_Y(i),
                 COLOUR_WHITE, COLOUR_BLACK);
  }

  draw_mode_scene(s_selected_option);
}

static void s_draw_star(uint8_t i) {
  put_pixel(s_stars[i][0], s_stars[i][1], s_star_colours[s_star_phase[i]]);
}

static void s_init_stars(void) {
  for (uint8_t i = 0; i < NUM_STARS; i++) {
    s_star_phase[i] = sys_rand(0, 4);
    s_draw_star(i);
  }
}

static void s_step_stars(void) {
  static uint32_t last_ms = 0;

  if (nucleo_f031k6_millis - last_ms < STAR_INTERVAL_MS)
    return;
  last_ms = nucleo_f031k6_millis;

  uint8_t i = sys_rand(0, NUM_STARS);
  s_star_phase[i] = (s_star_phase[i] + 1) & 3;
  s_draw_star(i);
}

static void s_step_play_blink(void) {
  static bool visible = true;
  bool show = (nucleo_f031k6_millis / PLAY_BLINK_MS) % 2 == 0;

  if (show == visible)
    return;
  visible = show;

  print_text(STRING(MENU_PLAY), PLAY_SCALE, PLAY_OFFSET_X, PLAY_OFFSET_Y,
             show ? COLOUR_WHITE : COLOUR_BLACK, COLOUR_BLACK);
}

static void s_step_walker(void) {
  static uint32_t last_ms = 0;
  static uint8_t x = WALKER_MIN_X;
  static bool left = false;

  if (nucleo_f031k6_millis - last_ms < WALK_INTERVAL_MS)
    return;
  last_ms = nucleo_f031k6_millis;

  if (x >= WALKER_MAX_X)
    left = true;
  else if (x <= WALKER_MIN_X)
    left = false;

  /* erase the columns being left behind */
  fill_rect(left ? x + IMG_char_right_width - 1 : x, WALKER_Y, 1,
            IMG_char_right_height, COLOUR_BLACK);
  fill_rect(left ? x - SHADOW_GAP + ENEMY_W - 1 : x - SHADOW_GAP, SHADOW_Y, 1,
            ENEMY_H, COLOUR_BLACK);

  x += left ? -1 : 1;

  const uint16_t *frame =
      (x / WALK_STRIDE) % 2 ? IMG_char_right_mov_rows : IMG_char_right_rows;

  put_image(x, WALKER_Y, IMG_char_right_width, IMG_char_right_height, frame,
            left ? ORIENTATION_HORIZONTAL : 0);

  /* it looks right, at the hero, even while running away */
  draw_shadow(x - SHADOW_GAP, SHADOW_Y, false, 1, 0);
}

static void SCENE_F(menu, s_render)() {
  fill_rect(0, 0, SCREEN_W, SCREEN_H, 0x0000);

  switch (s_state) {
  case MENU_STATE_HOME_MENU:
    draw_rect(0, 0, TITLE_INNER_DIMENSIONS, COLOUR_WHITE);

    print_title(STRING(MENU_TITLE_TOP), TITLE_SCALE, TITLE_OFFSET_X,
                TITLE_TOP_OFFSET_Y, COLOUR_RED, COLOUR_BLACK);
    print_title(STRING(MENU_TITLE_BOTTOM), TITLE_SCALE, TITLE_OFFSET_X,
                TITLE_BOTTOM_OFFSET_Y, COLOUR_WHITE, COLOUR_BLACK);

    print_text(STRING(MENU_PLAY), PLAY_SCALE, PLAY_OFFSET_X, PLAY_OFFSET_Y,
               COLOUR_WHITE, COLOUR_BLACK);

    print_text(STRING(MENU_HELP), HELP_HINT_SCALE,
               CENTER_X(STR_MENU_HELP_LEN, HELP_HINT_SCALE), HELP_HINT_Y,
               HELP_HINT_COLOUR, COLOUR_BLACK);

    s_render_best();
    s_init_stars();

    draw_torches(HOME_TORCH_LEFT_X, HOME_TORCH_RIGHT_X, HOME_TORCH_Y);
    draw_bricks(0, FLOOR_Y, SCREEN_W, FLOOR_H);

    break;
  case MENU_STATE_MODE_SELECT:
    set_text_style(TITLE_STYLE | TEXT_HEAVY);
    print_text(STRING(MODE_SELECT_TITLE), MODE_SELECT_SCALE,
               CENTER_X(STR_MODE_SELECT_TITLE_LEN, MODE_SELECT_SCALE), 0,
               COLOUR_WHITE, COLOUR_BLACK);
    set_text_style(TEXT_PLAIN);
    fill_rect(OPTION_BAR_X, TITLE_LINE_Y, OPTION_BAR_W, 1, COLOUR_WHITE);

    for (uint8_t i = 0; i < NUM_OPTIONS_MODE_SELECT; i++)
      s_draw_mode_option(i);

    s_render_mode_desc();

    draw_bricks(0, PILLAR_Y, PILLAR_W, PILLAR_H);
    draw_bricks(SCREEN_W - PILLAR_W, PILLAR_Y, PILLAR_W, PILLAR_H);
    draw_torches(MODE_TORCH_INSET, SCREEN_W - PILLAR_W + MODE_TORCH_INSET,
                 MODE_TORCH_Y);

    break;

    break;
  default:
    break;
  }
}

static void SCENE_F(menu, on_change)() {
  s_selected_option = 0;

  set_music_tempo_by_time(0); // Reset music tempo to the beginning of the track
  play_music(get_menu_music());

  SCENE_F(menu, s_render)();
}

static void home_menu_on_click() {
  play_sound_effect(SELECT_SOUND_NOTE, SELECT_SOUND_MS);

  s_state = MENU_STATE_MODE_SELECT;
  s_selected_option = 0;

  play_music(get_mode_select_music());

  SCENE_F(menu, s_render)();
}

void set_up_mode(uint8_t mode) {
  s_mode = mode;
  set_music_theme((music_theme_t)mode);

  switch (mode) {
  case MODE_SELECT_OPTION_ENDLESS:
    set_coin_generation_chance(ENDLESS_COIN_PERCENT);
    set_infobox_start_time(0);
    set_infobox_coins(0);
    set_enemy_difficulty(ENEMY_ENDLESS);

    break;
  case MODE_SELECT_OPTION_RANDOM:
    set_coin_generation_chance(
        sys_rand(RANDOM_COIN_PERCENT_MIN, RANDOM_COIN_PERCENT_MAX + 1));
    set_infobox_start_time(sys_rand(RANDOM_TIME_S_MIN, RANDOM_TIME_S_MAX + 1));
    set_infobox_coins(
        sys_rand(RANDOM_COIN_TARGET_MIN, RANDOM_COIN_TARGET_MAX + 1));
    set_enemy_difficulty((enemy_difficulty_t)sys_rand(0, 3));

    break;
  default: {
    const cfg_u8 *mode_values = s_mode_values[mode];

    set_coin_generation_chance(mode_values[0]);
    set_infobox_start_time(mode_values[1]);
    set_infobox_coins(mode_values[2]);
    set_enemy_difficulty((enemy_difficulty_t)mode);

    break;
  }
  }
}

uint8_t get_mode(void) { return s_mode; }

void draw_mode_name(uint8_t mode, uint8_t x, uint8_t y) {
  set_text_style(s_mode_styles[mode]);
  print_text(s_mode_select_options[mode], s_mode_select_option_sizes[mode],
             MODE_SELECT_SCALE, x, y, s_mode_select_option_colours[mode],
             COLOUR_BLACK);
  set_text_style(TEXT_PLAIN);
}

uint8_t mode_name_length(uint8_t mode) {
  return s_mode_select_option_sizes[mode];
}

static void mode_select_on_click() {
  play_sound_effect(START_SOUND_NOTE, START_SOUND_MS);
  s_state = MENU_STATE_HOME_MENU;

  if (s_selected_option == MODE_SELECT_OPTION_RETURN) {
    play_music(get_menu_music());

    s_selected_option = 0;
    SCENE_F(menu, s_render)();
    return;
  }

  set_up_mode(s_selected_option);
  change_scene(SCENE(game));
}

static void SCENE_F(menu, step)(const input_status *const input) {
  switch (s_state) {
  case MENU_STATE_HOME_MENU:
    s_step_stars();
    s_step_play_blink();
    s_step_walker();
    step_torches();

    static uint8_t ups = 0; /* Up three times shows who made this */
    if (input->trigger & BUTTON_UP && ++ups == 3) {
      ups = 0;
      fill_rect(0, BEST_OFFSET_Y - 2, SCREEN_W, 22, COLOUR_BLACK);
      print_text(STRING(MENU_AUTHOR_L1), 1, CENTER_X(STR_MENU_AUTHOR_L1_LEN, 1),
                 BEST_OFFSET_Y, COLOUR_CYAN, COLOUR_BLACK);
      print_text(STRING(MENU_AUTHOR_L2), 1, CENTER_X(STR_MENU_AUTHOR_L2_LEN, 1),
                 BEST_OFFSET_Y + 11, COLOUR_CYAN, COLOUR_BLACK);
    }

    if (input->trigger & BUTTON_ENTER)
      home_menu_on_click();

    if (input->trigger & BUTTON_DOWN) {
      s_state = MENU_STATE_HELP;
      draw_help_screen();
    }

    break;
  case MENU_STATE_MODE_SELECT: {
    step_torches();
    step_mode_fx(s_mode_select_option_colours[s_selected_option]);
    s_step_random_style();

    uint8_t previous = s_selected_option;

    if (step_options(input, NUM_OPTIONS_MODE_SELECT, &s_selected_option)) {
      s_draw_mode_option(previous);
      s_draw_mode_option(s_selected_option);
      s_render_mode_desc();
    }

    if (input->trigger & BUTTON_ENTER)
      mode_select_on_click();

    break;
  }
  case MENU_STATE_HELP:
    step_help_screen(input);

    if (input->trigger & BUTTON_ENTER) {
      s_state = MENU_STATE_HOME_MENU;
      SCENE_F(menu, s_render)();
    }
    break;
  default:
    break;
  }
}
