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
 * A note in two bytes: the pitch in Hz (0 for a rest) in the low 12 bits, and
 * which of MUSIC_LENGTHS it lasts in the top 4. Write one as NOTE(C5, Q).
 */
typedef uint16_t music_note;

/* the note lengths there are, in ms: add to both of these for a new one */
#define MUSIC_LENGTHS 80, 125, 200, 400, 600, 800, 1200
#define MUSIC_LENGTH_CODE(ms)                                                  \
  ((ms) == 80    ? 0                                                           \
   : (ms) == 125 ? 1                                                           \
   : (ms) == 200 ? 2                                                           \
   : (ms) == 400 ? 3                                                           \
   : (ms) == 600 ? 4                                                           \
   : (ms) == 800 ? 5                                                           \
                 : 6)
/* 0, or an error about an array's size for a length that isn't listed */
#define MUSIC_LENGTH_CHECK(ms)                                                 \
  (0 * sizeof(char[(ms) == 80 || (ms) == 125 || (ms) == 200 || (ms) == 400 ||  \
                           (ms) == 600 || (ms) == 800 || (ms) == 1200          \
                       ? 1                                                     \
                       : -1]))

#define NOTE(pitch, ms)                                                        \
  ((music_note)((pitch) | MUSIC_LENGTH_CODE(ms) << 12 | MUSIC_LENGTH_CHECK(ms)))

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
 * Moves the music on and updates the sound. Called every millisecond by the
 * SysTick interrupt, so drawing the screen doesn't hold a note up.
 */
void tick_music(void);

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