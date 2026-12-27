/**
 * @file: music_tracks.c
 * @desc: Predefined music tracks for background music
 * @auth: James Farrelly (C24402114)
 */

#include <stdbool.h>

#include <music_tracks.h>
#include <notes.h>
#include <rooms.h>

/* note lengths in ms */
#define T 80  /* twitch */
#define S 125 /* short */
#define E 200 /* eighth */
#define Q 400 /* quarter */
#define H 800 /* half */
#define R 0   /* rest */

#define NUM_ENDLESS 3

#define PHRASE(name, ...)                                                      \
  static const music_note name##_notes[] = {__VA_ARGS__};                      \
  static const music_phrase name = {name##_notes,                              \
                                    sizeof(name##_notes) / sizeof(music_note)}

/* beat is a drum pattern (see music.h) that repeats alongside the notes */
#define TRACK(name, looping, beat, beat_ms, ...)                               \
  static const music_phrase *const name##_order[] = {__VA_ARGS__};             \
  static const music_track name = {                                            \
      name##_order, sizeof(name##_order) / sizeof(music_phrase *), looping,    \
      beat, beat_ms}

/* ---- menus ---- */
PHRASE(menu_a, {C5, Q}, {E5, E}, {G5, E}, {C6, Q}, {G5, Q}, {A5, E}, {G5, E},
       {E5, Q}, {C5, H});
PHRASE(menu_b, {D5, Q}, {F5, E}, {A5, E}, {D6, Q}, {A5, Q}, {B5, E}, {A5, E},
       {F5, Q}, {D5, H});
PHRASE(menu_c, {F5, E}, {A5, E}, {C6, Q}, {E5, E}, {G5, E}, {C6, Q}, {D5, E},
       {G5, E}, {B5, Q}, {C6, H});
TRACK(menu_track, MUSIC_LOOP, "K.H.S.H.", E, &menu_a, &menu_b, &menu_a,
      &menu_c);

PHRASE(select_a, {C5, E}, {E5, E}, {G5, E}, {E5, E}, {A5, E}, {G5, E}, {E5, Q},
       {R, E});
PHRASE(select_b, {D5, E}, {F5, E}, {A5, E}, {F5, E}, {B5, E}, {A5, E}, {F5, Q},
       {R, E});
PHRASE(select_c, {E5, E}, {G5, E}, {C6, Q}, {B5, E}, {G5, E}, {D5, Q}, {R, Q});
TRACK(select_track, MUSIC_LOOP, "H.H.S.H.", E, &select_a, &select_a, &select_b,
      &select_c);

/* ---- Easy: a relaxed stroll, C major ---- */
PHRASE(stroll_a, {C5, E}, {E5, E}, {G5, Q}, {A5, E}, {G5, E}, {E5, Q});
PHRASE(stroll_b, {F5, E}, {A5, E}, {G5, Q}, {E5, E}, {D5, E}, {C5, Q});
PHRASE(stroll_c, {D5, E}, {E5, E}, {F5, E}, {D5, E}, {G5, Q}, {B4, Q});
PHRASE(stroll_d, {E5, Q}, {C5, E}, {E5, E}, {D5, Q}, {G4, Q}, {C5, H}, {R, H});
TRACK(stroll_track, MUSIC_LOOP, "K...H...S...H...", E, &stroll_a, &stroll_b,
      &stroll_a, &stroll_c, &stroll_a, &stroll_b, &stroll_c, &stroll_d);

/* ---- Endless 1: creeping, E minor ---- */
PHRASE(crypt_a, {E4, E}, {R, E}, {E4, E}, {G4, E}, {R, E}, {E4, E}, {D4, E},
       {E4, Q});
PHRASE(crypt_b, {E4, E}, {R, E}, {E4, E}, {G4, E}, {A4, E}, {AS4_Bb4, E},
       {A4, E}, {G4, Q});
PHRASE(crypt_c, {B4, Q}, {A4, E}, {G4, E}, {FS4_Gb4, Q}, {D4, E}, {FS4_Gb4, E},
       {E4, H});
PHRASE(crypt_d, {G4, S}, {A4, S}, {B4, Q}, {R, E}, {E5, Q}, {D5, E}, {B4, E},
       {C5, Q}, {B4, Q});
PHRASE(crypt_e, {B3, H}, {R, Q}, {E3, Q}, {R, Q}, {E3, Q});
TRACK(crypt_track, MUSIC_LOOP, "K..HK...K..HS...", E, &crypt_a, &crypt_b,
      &crypt_a, &crypt_c, &crypt_d, &crypt_c, &crypt_a, &crypt_b, &crypt_e);

/* ---- Medium: marching, D minor ---- */
PHRASE(march_a, {D4, E}, {D4, S}, {D4, S}, {F4, E}, {D4, E}, {A4, E}, {D4, E},
       {G4, E}, {F4, E});
PHRASE(march_b, {C4, E}, {C4, S}, {C4, S}, {E4, E}, {C4, E}, {G4, E}, {C4, E},
       {F4, E}, {E4, E});
PHRASE(march_c, {D5, Q}, {C5, E}, {A4, E}, {AS4_Bb4, Q}, {G4, Q}, {A4, H});
PHRASE(march_d, {F4, E}, {G4, E}, {A4, Q}, {D5, E}, {E5, E}, {F5, Q}, {E5, E},
       {CS5_Db5, E}, {D5, Q});
TRACK(march_track, MUSIC_LOOP, "K.SSK.S.", E, &march_a, &march_b, &march_a,
      &march_c, &march_d, &march_d, &march_b, &march_c);

/* ---- Hard: chase, A minor ---- */
PHRASE(chase_a, {A4, S}, {C5, S}, {E5, S}, {C5, S}, {A4, S}, {C5, S}, {E5, S},
       {C5, S});
PHRASE(chase_b, {G4, S}, {B4, S}, {D5, S}, {B4, S}, {G4, S}, {B4, S}, {D5, S},
       {B4, S});
PHRASE(chase_c, {F4, S}, {A4, S}, {C5, S}, {A4, S}, {E4, S}, {GS4_Ab4, S},
       {B4, S}, {GS4_Ab4, S});
PHRASE(chase_d, {E5, Q}, {D5, E}, {C5, E}, {B4, Q}, {C5, E}, {D5, E}, {C5, Q},
       {A4, Q});
PHRASE(chase_e, {A5, E}, {R, E}, {GS5_Ab5, E}, {R, E}, {G5, E}, {R, E},
       {FS5_Gb5, E}, {E5, Q});
TRACK(chase_track, MUSIC_LOOP, "K.H.S.HK", S, &chase_a, &chase_a, &chase_b,
      &chase_c, &chase_a, &chase_d, &chase_b, &chase_c, &chase_e);

/* ---- Endless 2: deeper down, G minor ---- */
PHRASE(abyss_a, {G3, Q}, {AS3_Bb3, E}, {D4, E}, {CS4_Db4, Q}, {G3, Q});
PHRASE(abyss_b, {G4, E}, {R, E}, {FS4_Gb4, E}, {R, E}, {D4, Q}, {DS4_Eb4, Q});
PHRASE(abyss_c, {D5, H}, {C5, E}, {AS4_Bb4, E}, {A4, Q}, {G4, H});
TRACK(abyss_track, MUSIC_LOOP, "K.......K.K.....", E, &abyss_a, &abyss_a,
      &abyss_b, &abyss_a, &abyss_c, &abyss_b);

/* ---- Endless 3: the storm, B minor ---- */
PHRASE(storm_a, {B4, S}, {B4, S}, {D5, S}, {B4, S}, {FS5_Gb5, E}, {E5, E},
       {D5, E});
PHRASE(storm_b, {A4, S}, {A4, S}, {CS5_Db5, S}, {A4, S}, {E5, E}, {D5, E},
       {CS5_Db5, E});
PHRASE(storm_c, {G5, E}, {FS5_Gb5, E}, {E5, E}, {D5, E}, {CS5_Db5, Q},
       {FS5_Gb5, Q});
TRACK(storm_track, MUSIC_LOOP, "K.SKK.S.", S, &storm_a, &storm_a, &storm_b,
      &storm_c, &storm_a, &storm_b, &storm_c, &storm_c);

/* ---- Random: jumpy phrases in no fixed order ---- */
PHRASE(chaos_a, {C5, T}, {FS5_Gb5, T}, {D4, T}, {R, S}, {A5, E}, {R, T},
       {CS4_Db4, Q});
PHRASE(chaos_b, {E6, T}, {R, T}, {E6, T}, {R, Q}, {G3, E}, {GS3_Ab3, E});
PHRASE(chaos_c, {C4, T}, {E4, T}, {GS4_Ab4, T}, {C5, T}, {E5, T}, {GS5_Ab5, T},
       {C6, Q}, {R, E});
PHRASE(chaos_d, {AS4_Bb4, Q}, {R, T}, {B4, T}, {F4, E}, {B5, T}, {F5, T},
       {R, S});
PHRASE(chaos_e, {D5, S}, {D5, T}, {R, E}, {DS5_Eb5, H});
/* 13 drum steps, so the beat never lines up the same way twice in a row */
TRACK(chaos_track, MUSIC_SHUFFLE, "K.HHS..K.SH.H", S, &chaos_a, &chaos_b,
      &chaos_c, &chaos_d, &chaos_e);

/* ---- the full map: calm and curious, D major ---- */
PHRASE(chart_a, {D4, E}, {A4, E}, {FS5_Gb5, E}, {A4, E}, {E5, E}, {A4, E},
       {CS5_Db5, E}, {A4, E});
PHRASE(chart_b, {G4, E}, {B4, E}, {FS5_Gb5, E}, {B4, E}, {E5, E}, {B4, E},
       {D5, Q});
PHRASE(chart_c, {FS5_Gb5, Q}, {E5, E}, {D5, E}, {B4, Q}, {CS5_Db5, Q},
       {D5, H}, {R, Q});
TRACK(chart_track, MUSIC_LOOP, "H...H...K...H...", E, &chart_a, &chart_b,
      &chart_a, &chart_c);

/* ---- results, played once ---- */
PHRASE(victory_a, {C5, E}, {C5, E}, {C5, E}, {C5, 600}, {GS4_Ab4, 600},
       {AS4_Bb4, 600}, {C5, E}, {AS4_Bb4, E}, {C5, H});
PHRASE(victory_b, {G5, E}, {F5, E}, {E5, E}, {D5, E}, {C5, 1200});
TRACK(victory_track, MUSIC_ONCE, 0, 0, &victory_a, &victory_b);

PHRASE(defeat_a, {C5, Q}, {B4, Q}, {AS4_Bb4, Q}, {A4, Q}, {GS4_Ab4, Q}, {G4, Q},
       {FS4_Gb4, Q}, {F4, 600}, {R, E});
PHRASE(defeat_b, {F4, E}, {E4, E}, {DS4_Eb4, 600}, {D4, 1200});
TRACK(defeat_track, MUSIC_ONCE, 0, 0, &defeat_a, &defeat_b);

/* quitting: a shrug, not a funeral */
PHRASE(quit_a, {G5, E}, {E5, E}, {C5, Q}, {R, E}, {D5, S}, {CS5_Db5, S},
       {C5, H});
TRACK(quit_track, MUSIC_ONCE, 0, 0, &quit_a);

const music_track *get_menu_music(void) { return &menu_track; }

const music_track *get_mode_select_music(void) { return &select_track; }

const music_track *get_map_music(void) { return &chart_track; }

static music_theme_t s_theme = THEME_EASY;

void set_music_theme(music_theme_t theme) { s_theme = theme; }

const music_track *get_game_music(void) {
  static const music_track *const endless[NUM_ENDLESS] = {
      &crypt_track, &abyss_track, &storm_track};

  switch (s_theme) {
  case THEME_MEDIUM:
    return &march_track;
  case THEME_HARD:
    return &chase_track;
  case THEME_RANDOM:
    return &chaos_track;
  case THEME_ENDLESS: {
    uint8_t theme = get_floor() - 1;

    while (theme >= NUM_ENDLESS) /* cheaper than % on a Cortex-M0 */
      theme -= NUM_ENDLESS;

    return endless[theme];
  }
  default:
    return &stroll_track;
  }
}

const music_track *get_victory_music(void) { return &victory_track; }

const music_track *get_defeat_music(void) { return &defeat_track; }

const music_track *get_quit_music(void) { return &quit_track; }
/* ---- the secret tune: Left, Right, Left, Right on the pause screen ---- */
PHRASE(secret_a, {G5, S}, {E5, S}, {C5, S}, {E5, S}, {G5, S}, {C6, E}, {R, S},
       {A5, S}, {B5, S}, {C6, S}, {D6, E}, {B5, S}, {C6, H});
TRACK(secret_track, MUSIC_ONCE, 0, 0, &secret_a);

const music_track *get_secret_music(void) { return &secret_track; }
