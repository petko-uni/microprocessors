/**
 * @file: music_tracks.h
 * @desc: Predefined music tracks for background music
 * @auth: James Farrelly (C24402114)
 */

#ifndef MUSIC_TRACKS_H_
#define MUSIC_TRACKS_H_

#include <music.h>

/**
 * Get the menu background music track
 */
const music_track *get_menu_music(void);

/**
 * Get the mode select background music track
 */
const music_track *get_mode_select_music(void);

/* in the same order as the mode select menu */
typedef enum {
  THEME_EASY,
  THEME_MEDIUM,
  THEME_HARD,
  THEME_ENDLESS,
  THEME_RANDOM
} music_theme_t;

/**
 * Choose the game music for the mode about to be played
 */
void set_music_theme(music_theme_t theme);

/**
 * Get the game background music track
 */
const music_track *get_game_music(void);

/**
 * Get the music for the full screen map
 */
const music_track *get_map_music(void);

/**
 * Get the victory music track (plays once)
 */
const music_track *get_victory_music(void);
/**
 * Get the defeat music track (plays once)
 */
const music_track *get_defeat_music(void);

/**
 * Get the tune for giving up (plays once)
 */
const music_track *get_quit_music(void);
/**
 * Get the tune hidden on the pause screen (plays once)
 */
const music_track *get_secret_music(void);

#endif // MUSIC_TRACKS_H_