/* src/scenes/menu_scene.c, with the mode values changeable */
#include <string.h>

#include <scenes.h>

/* used by s_mode_values, which is filled in from the settings later */
#undef EASY_COIN_PERCENT
#define EASY_COIN_PERCENT GODDEF_EASY_COIN_PERCENT
#undef EASY_TIME_S
#define EASY_TIME_S GODDEF_EASY_TIME_S
#undef EASY_COIN_TARGET
#define EASY_COIN_TARGET GODDEF_EASY_COIN_TARGET
#undef MEDIUM_COIN_PERCENT
#define MEDIUM_COIN_PERCENT GODDEF_MEDIUM_COIN_PERCENT
#undef MEDIUM_TIME_S
#define MEDIUM_TIME_S GODDEF_MEDIUM_TIME_S
#undef MEDIUM_COIN_TARGET
#define MEDIUM_COIN_TARGET GODDEF_MEDIUM_COIN_TARGET
#undef HARD_COIN_PERCENT
#define HARD_COIN_PERCENT GODDEF_HARD_COIN_PERCENT
#undef HARD_TIME_S
#define HARD_TIME_S GODDEF_HARD_TIME_S
#undef HARD_COIN_TARGET
#define HARD_COIN_TARGET GODDEF_HARD_COIN_TARGET

#undef STAR_DIM_COLOUR
#define STAR_DIM_COLOUR GODDEF_STAR_DIM_COLOUR

#include <god.h>

#include <scenes/menu_scene.c>

#undef EASY_COIN_PERCENT
#define EASY_COIN_PERCENT (god_value[GOD_EASY_COIN_PERCENT])
#undef EASY_TIME_S
#define EASY_TIME_S (god_value[GOD_EASY_TIME_S])
#undef EASY_COIN_TARGET
#define EASY_COIN_TARGET (god_value[GOD_EASY_COIN_TARGET])
#undef MEDIUM_COIN_PERCENT
#define MEDIUM_COIN_PERCENT (god_value[GOD_MEDIUM_COIN_PERCENT])
#undef MEDIUM_TIME_S
#define MEDIUM_TIME_S (god_value[GOD_MEDIUM_TIME_S])
#undef MEDIUM_COIN_TARGET
#define MEDIUM_COIN_TARGET (god_value[GOD_MEDIUM_COIN_TARGET])
#undef HARD_COIN_PERCENT
#define HARD_COIN_PERCENT (god_value[GOD_HARD_COIN_PERCENT])
#undef HARD_TIME_S
#define HARD_TIME_S (god_value[GOD_HARD_TIME_S])
#undef HARD_COIN_TARGET
#define HARD_COIN_TARGET (god_value[GOD_HARD_COIN_TARGET])

#undef STAR_DIM_COLOUR
#define STAR_DIM_COLOUR (god_value[GOD_STAR_DIM_COLOUR])

void god_apply_modes(void) {
  const uint8_t values[3][3] = {
      {EASY_COIN_PERCENT, EASY_TIME_S, EASY_COIN_TARGET},
      {MEDIUM_COIN_PERCENT, MEDIUM_TIME_S, MEDIUM_COIN_TARGET},
      {HARD_COIN_PERCENT, HARD_TIME_S, HARD_COIN_TARGET}};

  memcpy(s_mode_values, values, sizeof(values));

  for (size_t i = 0; i < sizeof(s_star_colours) / sizeof(*s_star_colours); i++)
    if (i & 1) /* the dim stars */
      s_star_colours[i] = STAR_DIM_COLOUR;
}
