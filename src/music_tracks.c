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
PHRASE(menu_a, NOTE(C5, Q), NOTE(E5, E), NOTE(G5, E), NOTE(C6, Q), NOTE(G5, Q), NOTE(A5, E), NOTE(G5, E),
       NOTE(E5, Q), NOTE(C5, H));
PHRASE(menu_b, NOTE(D5, Q), NOTE(F5, E), NOTE(A5, E), NOTE(D6, Q), NOTE(A5, Q), NOTE(B5, E), NOTE(A5, E),
       NOTE(F5, Q), NOTE(D5, H));
PHRASE(menu_c, NOTE(F5, E), NOTE(A5, E), NOTE(C6, Q), NOTE(E5, E), NOTE(G5, E), NOTE(C6, Q), NOTE(D5, E),
       NOTE(G5, E), NOTE(B5, Q), NOTE(C6, H));
TRACK(menu_track, MUSIC_LOOP, "K.H.S.H.", E, &menu_a, &menu_b, &menu_a,
      &menu_c);

PHRASE(select_a, NOTE(C5, E), NOTE(E5, E), NOTE(G5, E), NOTE(E5, E), NOTE(A5, E), NOTE(G5, E), NOTE(E5, Q),
       NOTE(R, E));
PHRASE(select_b, NOTE(D5, E), NOTE(F5, E), NOTE(A5, E), NOTE(F5, E), NOTE(B5, E), NOTE(A5, E), NOTE(F5, Q),
       NOTE(R, E));
PHRASE(select_c, NOTE(E5, E), NOTE(G5, E), NOTE(C6, Q), NOTE(B5, E), NOTE(G5, E), NOTE(D5, Q), NOTE(R, Q));
TRACK(select_track, MUSIC_LOOP, "H.H.S.H.", E, &select_a, &select_a, &select_b,
      &select_c);

/* ---- Easy: a relaxed stroll, C major ---- */
PHRASE(stroll_a, NOTE(C5, E), NOTE(E5, E), NOTE(G5, Q), NOTE(A5, E), NOTE(G5, E), NOTE(E5, Q));
PHRASE(stroll_b, NOTE(F5, E), NOTE(A5, E), NOTE(G5, Q), NOTE(E5, E), NOTE(D5, E), NOTE(C5, Q));
PHRASE(stroll_c, NOTE(D5, E), NOTE(E5, E), NOTE(F5, E), NOTE(D5, E), NOTE(G5, Q), NOTE(B4, Q));
PHRASE(stroll_d, NOTE(E5, Q), NOTE(C5, E), NOTE(E5, E), NOTE(D5, Q), NOTE(G4, Q), NOTE(C5, H), NOTE(R, H));
TRACK(stroll_track, MUSIC_LOOP, "K...H...S...H...", E, &stroll_a, &stroll_b,
      &stroll_a, &stroll_c, &stroll_a, &stroll_b, &stroll_c, &stroll_d);

/* ---- Endless 1: creeping, E minor ---- */
PHRASE(crypt_a, NOTE(E4, E), NOTE(R, E), NOTE(E4, E), NOTE(G4, E), NOTE(R, E), NOTE(E4, E), NOTE(D4, E),
       NOTE(E4, Q));
PHRASE(crypt_b, NOTE(E4, E), NOTE(R, E), NOTE(E4, E), NOTE(G4, E), NOTE(A4, E), NOTE(AS4_Bb4, E),
       NOTE(A4, E), NOTE(G4, Q));
PHRASE(crypt_c, NOTE(B4, Q), NOTE(A4, E), NOTE(G4, E), NOTE(FS4_Gb4, Q), NOTE(D4, E), NOTE(FS4_Gb4, E),
       NOTE(E4, H));
PHRASE(crypt_d, NOTE(G4, S), NOTE(A4, S), NOTE(B4, Q), NOTE(R, E), NOTE(E5, Q), NOTE(D5, E), NOTE(B4, E),
       NOTE(C5, Q), NOTE(B4, Q));
PHRASE(crypt_e, NOTE(B3, H), NOTE(R, Q), NOTE(E3, Q), NOTE(R, Q), NOTE(E3, Q));
TRACK(crypt_track, MUSIC_LOOP, "K..HK...K..HS...", E, &crypt_a, &crypt_b,
      &crypt_a, &crypt_c, &crypt_d, &crypt_c, &crypt_a, &crypt_b, &crypt_e);

/* ---- Medium: marching, D minor ---- */
PHRASE(march_a, NOTE(D4, E), NOTE(D4, S), NOTE(D4, S), NOTE(F4, E), NOTE(D4, E), NOTE(A4, E), NOTE(D4, E),
       NOTE(G4, E), NOTE(F4, E));
PHRASE(march_b, NOTE(C4, E), NOTE(C4, S), NOTE(C4, S), NOTE(E4, E), NOTE(C4, E), NOTE(G4, E), NOTE(C4, E),
       NOTE(F4, E), NOTE(E4, E));
PHRASE(march_c, NOTE(D5, Q), NOTE(C5, E), NOTE(A4, E), NOTE(AS4_Bb4, Q), NOTE(G4, Q), NOTE(A4, H));
PHRASE(march_d, NOTE(F4, E), NOTE(G4, E), NOTE(A4, Q), NOTE(D5, E), NOTE(E5, E), NOTE(F5, Q), NOTE(E5, E),
       NOTE(CS5_Db5, E), NOTE(D5, Q));
TRACK(march_track, MUSIC_LOOP, "K.SSK.S.", E, &march_a, &march_b, &march_a,
      &march_c, &march_d, &march_d, &march_b, &march_c);

/* ---- Hard: chase, A minor ---- */
PHRASE(chase_a, NOTE(A4, S), NOTE(C5, S), NOTE(E5, S), NOTE(C5, S), NOTE(A4, S), NOTE(C5, S), NOTE(E5, S),
       NOTE(C5, S));
PHRASE(chase_b, NOTE(G4, S), NOTE(B4, S), NOTE(D5, S), NOTE(B4, S), NOTE(G4, S), NOTE(B4, S), NOTE(D5, S),
       NOTE(B4, S));
PHRASE(chase_c, NOTE(F4, S), NOTE(A4, S), NOTE(C5, S), NOTE(A4, S), NOTE(E4, S), NOTE(GS4_Ab4, S),
       NOTE(B4, S), NOTE(GS4_Ab4, S));
PHRASE(chase_d, NOTE(E5, Q), NOTE(D5, E), NOTE(C5, E), NOTE(B4, Q), NOTE(C5, E), NOTE(D5, E), NOTE(C5, Q),
       NOTE(A4, Q));
PHRASE(chase_e, NOTE(A5, E), NOTE(R, E), NOTE(GS5_Ab5, E), NOTE(R, E), NOTE(G5, E), NOTE(R, E),
       NOTE(FS5_Gb5, E), NOTE(E5, Q));
TRACK(chase_track, MUSIC_LOOP, "K.H.S.HK", S, &chase_a, &chase_a, &chase_b,
      &chase_c, &chase_a, &chase_d, &chase_b, &chase_c, &chase_e);

/* ---- Endless 2: deeper down, G minor ---- */
PHRASE(abyss_a, NOTE(G3, Q), NOTE(AS3_Bb3, E), NOTE(D4, E), NOTE(CS4_Db4, Q), NOTE(G3, Q));
PHRASE(abyss_b, NOTE(G4, E), NOTE(R, E), NOTE(FS4_Gb4, E), NOTE(R, E), NOTE(D4, Q), NOTE(DS4_Eb4, Q));
PHRASE(abyss_c, NOTE(D5, H), NOTE(C5, E), NOTE(AS4_Bb4, E), NOTE(A4, Q), NOTE(G4, H));
TRACK(abyss_track, MUSIC_LOOP, "K.......K.K.....", E, &abyss_a, &abyss_a,
      &abyss_b, &abyss_a, &abyss_c, &abyss_b);

/* ---- Endless 3: the storm, B minor ---- */
PHRASE(storm_a, NOTE(B4, S), NOTE(B4, S), NOTE(D5, S), NOTE(B4, S), NOTE(FS5_Gb5, E), NOTE(E5, E),
       NOTE(D5, E));
PHRASE(storm_b, NOTE(A4, S), NOTE(A4, S), NOTE(CS5_Db5, S), NOTE(A4, S), NOTE(E5, E), NOTE(D5, E),
       NOTE(CS5_Db5, E));
PHRASE(storm_c, NOTE(G5, E), NOTE(FS5_Gb5, E), NOTE(E5, E), NOTE(D5, E), NOTE(CS5_Db5, Q),
       NOTE(FS5_Gb5, Q));
TRACK(storm_track, MUSIC_LOOP, "K.SKK.S.", S, &storm_a, &storm_a, &storm_b,
      &storm_c, &storm_a, &storm_b, &storm_c, &storm_c);

/* ---- Random: jumpy phrases in no fixed order ---- */
PHRASE(chaos_a, NOTE(C5, T), NOTE(FS5_Gb5, T), NOTE(D4, T), NOTE(R, S), NOTE(A5, E), NOTE(R, T),
       NOTE(CS4_Db4, Q));
PHRASE(chaos_b, NOTE(E6, T), NOTE(R, T), NOTE(E6, T), NOTE(R, Q), NOTE(G3, E), NOTE(GS3_Ab3, E));
PHRASE(chaos_c, NOTE(C4, T), NOTE(E4, T), NOTE(GS4_Ab4, T), NOTE(C5, T), NOTE(E5, T), NOTE(GS5_Ab5, T),
       NOTE(C6, Q), NOTE(R, E));
PHRASE(chaos_d, NOTE(AS4_Bb4, Q), NOTE(R, T), NOTE(B4, T), NOTE(F4, E), NOTE(B5, T), NOTE(F5, T),
       NOTE(R, S));
PHRASE(chaos_e, NOTE(D5, S), NOTE(D5, T), NOTE(R, E), NOTE(DS5_Eb5, H));
/* 13 drum steps, so the beat never lines up the same way twice in a row */
TRACK(chaos_track, MUSIC_SHUFFLE, "K.HHS..K.SH.H", S, &chaos_a, &chaos_b,
      &chaos_c, &chaos_d, &chaos_e);

/* ---- the full map: calm and curious, D major ---- */
PHRASE(chart_a, NOTE(D4, E), NOTE(A4, E), NOTE(FS5_Gb5, E), NOTE(A4, E), NOTE(E5, E), NOTE(A4, E),
       NOTE(CS5_Db5, E), NOTE(A4, E));
PHRASE(chart_b, NOTE(G4, E), NOTE(B4, E), NOTE(FS5_Gb5, E), NOTE(B4, E), NOTE(E5, E), NOTE(B4, E),
       NOTE(D5, Q));
PHRASE(chart_c, NOTE(FS5_Gb5, Q), NOTE(E5, E), NOTE(D5, E), NOTE(B4, Q), NOTE(CS5_Db5, Q),
       NOTE(D5, H), NOTE(R, Q));
TRACK(chart_track, MUSIC_LOOP, "H...H...K...H...", E, &chart_a, &chart_b,
      &chart_a, &chart_c);

/* ---- results, played once ---- */
PHRASE(victory_a, NOTE(C5, E), NOTE(C5, E), NOTE(C5, E), NOTE(C5, 600), NOTE(GS4_Ab4, 600),
       NOTE(AS4_Bb4, 600), NOTE(C5, E), NOTE(AS4_Bb4, E), NOTE(C5, H));
PHRASE(victory_b, NOTE(G5, E), NOTE(F5, E), NOTE(E5, E), NOTE(D5, E), NOTE(C5, 1200));
TRACK(victory_track, MUSIC_ONCE, 0, 0, &victory_a, &victory_b);

PHRASE(defeat_a, NOTE(C5, Q), NOTE(B4, Q), NOTE(AS4_Bb4, Q), NOTE(A4, Q), NOTE(GS4_Ab4, Q), NOTE(G4, Q),
       NOTE(FS4_Gb4, Q), NOTE(F4, 600), NOTE(R, E));
PHRASE(defeat_b, NOTE(F4, E), NOTE(E4, E), NOTE(DS4_Eb4, 600), NOTE(D4, 1200));
TRACK(defeat_track, MUSIC_ONCE, 0, 0, &defeat_a, &defeat_b);

/* quitting: a shrug, not a funeral */
PHRASE(quit_a, NOTE(G5, E), NOTE(E5, E), NOTE(C5, Q), NOTE(R, E), NOTE(D5, S), NOTE(CS5_Db5, S),
       NOTE(C5, H));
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
PHRASE(secret_a, NOTE(G5, S), NOTE(E5, S), NOTE(C5, S), NOTE(E5, S), NOTE(G5, S), NOTE(C6, E), NOTE(R, S),
       NOTE(A5, S), NOTE(B5, S), NOTE(C6, S), NOTE(D6, E), NOTE(B5, S), NOTE(C6, H));
TRACK(secret_track, MUSIC_ONCE, 0, 0, &secret_a);

const music_track *get_secret_music(void) { return &secret_track; }
