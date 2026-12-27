/**
 * @file: music.c
 * @desc: Background music system with audio mixing implementation
 * @auth: James Farrelly (C24402114)
 */

#include <nucleo_f031k6/clock.h>
#include <nucleo_f031k6/sound.h>

#include <debug.h>
#include <music.h>
#include <rand.h>
#include <game_config.h>

#define LATE_MS 100u /* further behind than this: don't try to catch up */

/* drum sounds: how long each lasts, and the pitches used */

/* Current music state */
static const music_track *s_current_track = 0;
static uint8_t s_phrase_index = 0;
static uint8_t s_note_index = 0;
static uint32_t s_note_start_time = 0;

/* Drum state */
static uint8_t s_beat_index = 0;
static uint32_t s_beat_time = 0;
static uint16_t s_noise = 1;

static uint32_t s_output = 0; /* what the buzzer is playing now */

/* Sound effect state */
static uint32_t s_effect_frequency = 0;
static uint32_t s_effect_end_time = 0;

/* Tempo adjustment based on time remaining */
static uint16_t s_tempo_multiplier =
    TEMPO_NORMAL_PERCENT; /* Percentage: 100 = normal, 150 = 1.5x speed */

static const music_note *s_current_note(void) {
  return &s_current_track->phrases[s_phrase_index]->notes[s_note_index];
}

/* only touch the timer on a change, as that restarts the wave */
static void s_play(uint32_t frequency) {
  if (frequency == s_output)
    return;

  s_output = frequency;
  play_nucleo_f031k6_sound(frequency);
}

static uint32_t s_random_pitch(uint32_t low) {
  /* 16 bit xorshift */
  s_noise ^= s_noise << 7;
  s_noise ^= s_noise >> 9;
  s_noise ^= s_noise << 8;

  return low + (s_noise & DRUM_NOISE_SPAN_HZ);
}

/* the drum's pitch at this moment, or 0 if none is sounding */
static uint32_t s_drum(uint32_t now) {
  if (!s_current_track->beat)
    return 0;

  uint32_t step = (s_current_track->beat_ms * 100u) / s_tempo_multiplier;

  if (now - s_beat_time >= step) {
    s_beat_time += step;
    if (now - s_beat_time >= LATE_MS)
      s_beat_time = now;

    if (!s_current_track->beat[++s_beat_index])
      s_beat_index = 0;
  }

  uint32_t t = now - s_beat_time;

  switch (s_current_track->beat[s_beat_index]) {
  case 'K':
    return t < KICK_MS ? KICK_START_HZ - KICK_FALL_HZ * t : 0;
  case 'S':
    return t < SNARE_MS ? s_random_pitch(SNARE_LOW_HZ) : 0;
  case 'H':
    return t < HAT_MS ? s_random_pitch(HAT_LOW_HZ) : 0;
  default:
    return 0;
  }
}

static uint8_t s_random_phrase(const music_track *track) {
  return sys_rand(0, track->length);
}

void init_music(void) {
  init_nucleo_f031k6_sound();
  s_output = 0;

  s_current_track = 0;
  s_phrase_index = s_note_index = 0;
  s_note_start_time = 0;
  s_effect_frequency = 0;
  s_effect_end_time = 0;
  s_tempo_multiplier = TEMPO_NORMAL_PERCENT;

  DBG_INFO("Music system initialized");
}

void play_music(const music_track *track) {
  if (track == 0)
    return;

  s_current_track = track;
  s_phrase_index = track->loop == MUSIC_SHUFFLE ? s_random_phrase(track) : 0;
  s_note_index = 0;
  s_beat_index = 0;
  s_note_start_time = s_beat_time = nucleo_f031k6_millis;

  if (s_effect_frequency == 0)
    s_play(s_current_note()->frequency);

  DBG_INFO("Starting music track with %d phrases", track->length);
}

void stop_music(void) {
  s_current_track = 0;
  s_phrase_index = s_note_index = 0;

  /* Only stop sound if no effect is playing */
  if (s_effect_frequency == 0) {
    s_play(0);
  }

  DBG_INFO("Music stopped");
}

void step_music(void) {
  uint32_t current_time = nucleo_f031k6_millis;

  /* a sound effect takes priority until it has finished */
  if (s_effect_frequency != 0) {
    if (current_time < s_effect_end_time)
      return;

    s_effect_frequency = 0;
    DBG_DEBUG("Sound effect finished");
  }

  /* If no music is playing, ensure sound is off */
  if (s_current_track == 0) {
    s_play(0);
    return;
  }

  /* Check if current note has finished */
  const music_note *current_note = s_current_note();

  /* 100u instead of 100, to avoid signed division */
  uint32_t adjusted_duration =
      (current_note->duration * 100u) / s_tempo_multiplier;

  if (current_time - s_note_start_time >= adjusted_duration) {
    if (++s_note_index >= s_current_track->phrases[s_phrase_index]->length) {
      s_note_index = 0;

      if (s_current_track->loop == MUSIC_SHUFFLE)
        s_phrase_index = s_random_phrase(s_current_track);
      else if (++s_phrase_index >= s_current_track->length) {
        if (!s_current_track->loop) {
          stop_music();
          return;
        }

        s_phrase_index = 0;
        DBG_DEBUG("Music looping");
      }
    }

    /* carry on from when the last note should have ended, to stay on the beat
     */
    s_note_start_time += adjusted_duration;
    if (current_time - s_note_start_time >= LATE_MS)
      s_note_start_time = current_time;

    current_note = s_current_note();
    adjusted_duration = (current_note->duration * 100u) / s_tempo_multiplier;
  }

  /* a short silence ends each note; drums cut in over the top */
  uint32_t frequency = current_note->frequency;
  if (current_time - s_note_start_time + NOTE_GAP_MS >= adjusted_duration)
    frequency = 0;

  uint32_t drum = s_drum(current_time);
  s_play(drum ? drum : frequency);
}

void play_sound_effect(uint32_t frequency, uint16_t duration) {
  if (frequency == 0)
    return;

  s_effect_frequency = frequency;
  s_effect_end_time = nucleo_f031k6_millis + duration;

  s_play(frequency);

  DBG_INFO("Playing sound effect: %dHz for %dms", frequency, duration);
}

void set_music_tempo_by_time(uint16_t time_remaining) {
  /* faster as time runs low; 0 means there is no timer */
  if (time_remaining == 0 || time_remaining >= TEMPO_LOW_1_S) {
    s_tempo_multiplier = TEMPO_NORMAL_PERCENT;
  } else if (time_remaining >= TEMPO_LOW_2_S) {
    s_tempo_multiplier = TEMPO_LOW_1_PERCENT;
  } else if (time_remaining >= TEMPO_LOW_3_S) {
    s_tempo_multiplier = TEMPO_LOW_2_PERCENT;
  } else if (time_remaining >= TEMPO_LOW_4_S) {
    s_tempo_multiplier = TEMPO_LOW_3_PERCENT;
  } else {
    s_tempo_multiplier = TEMPO_LOW_4_PERCENT;
  }
}
