/**
 * @file: music.h
 * @desc: Background music system with audio mixing support
 * @auth: James Farrelly (C24402114)
 */

#ifndef MUSIC_H_
#define MUSIC_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * Musical note entry in a melody
 * Contains frequency and duration information
 */
typedef struct {
  uint16_t frequency; /* Frequency in Hz, 0 for rest/silence */
  uint16_t duration;  /* Duration in milliseconds */
} music_note;

/**
 * A short run of notes that tracks can reuse
 */
typedef struct {
  const music_note *notes;
  uint8_t length; /* Number of notes in the phrase */
} music_phrase;

#define MUSIC_ONCE 0
#define MUSIC_LOOP 1
#define MUSIC_SHUFFLE 2 /* loops, picking the next phrase at random */

/**
 * Music track definition: phrases played in order
 */
typedef struct {
  const music_phrase *const *phrases;
  uint8_t length; /* Number of phrases in the track */
  uint8_t loop;   /* MUSIC_ONCE, MUSIC_LOOP or MUSIC_SHUFFLE */
  const char
      *beat; /* drum pattern, or 0 for none: K kick, S snare, H hat, . rest */
  uint8_t beat_ms; /* length of each step in the pattern */
} music_track;

/**
 * Initialize the music system
 */
void init_music(void);

/**
 * Play a music track in the background
 *
 * @param track Pointer to the music track to play
 */
void play_music(const music_track *track);

/**
 * Stop the currently playing music
 */
void stop_music(void);

/* silences everything, music and effects, until toggled back */
void toggle_mute(void);
bool music_muted(void);

/**
 * Update the music system (should be called regularly)
 * This advances the music playback based on elapsed time
 */
void step_music(void);

/**
 * Play a sound effect (overrides background music temporarily)
 *
 * @param frequency The frequency in Hz
 * @param duration Duration in milliseconds
 */
void play_sound_effect(uint32_t frequency, uint16_t duration);

/**
 * Set the time-based speed multiplier for music playback
 * Music speeds up as time runs low to create urgency
 *
 * @param time_remaining Time remaining in seconds (0 = no timer)
 */
void set_music_tempo_by_time(uint16_t time_remaining);

#endif // MUSIC_H_