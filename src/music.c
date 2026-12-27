/**
 * @file: music.c
 * @desc: Background music system with audio mixing implementation
 * @auth: James Farrelly (C24402114)
 */

#include <stm32f031x6.h>

#include <nucleo_f031k6/clock.h>
#include <nucleo_f031k6/sound.h>

#include <music.h>
#include <game_config.h>

/*
 * tick_music() runs from an interrupt, so anything that changes more than one
 * of these from the game has interrupts off while it does.
 */

#define LATE_MS 100u /* further behind than this: don't try to catch up */
#define PITCH_MASK 0x0fffu
#define LENGTH_SHIFT 12

static const uint16_t s_lengths[] = {MUSIC_LENGTHS};

/* Current music state */
static const music_track *s_current_track = 0;
static uint8_t s_phrase_index = 0;
static uint8_t s_note_index = 0;
static uint32_t s_note_start_time = 0;

/* Drum state */
static uint8_t s_beat_index = 0;
static uint32_t s_beat_time = 0;
static uint16_t s_noise = 1;

/* Sound effect state */
static uint16_t s_effect_frequency = 0;
static uint32_t s_effect_end_time = 0;

static bool s_muted = false;

/* what was last sent to the driver */
static uint16_t s_sent_melody, s_sent_drum, s_sent_effect;
static uint8_t s_sent_level;

/* Tempo adjustment based on time remaining */
static uint16_t s_tempo_multiplier =
    TEMPO_AT_START; /* Percentage: 100 = normal, 150 = 1.5x speed */

static music_note s_current_note(void) {
  return s_current_track->phrases[s_phrase_index]->notes[s_note_index];
}

/* the note's length in ms at the current tempo */
static uint32_t s_current_length(void) {
  /* 100u instead of 100, to avoid signed division */
  return (s_lengths[s_current_note() >> LENGTH_SHIFT] * 100u) /
         s_tempo_multiplier;
}

/* only touch the hardware on a change */
static void s_send(uint16_t melody, uint8_t level, uint16_t drum,
                   uint16_t effect) {
  if (s_muted)
    melody = drum = effect = 0;

  if (melody == s_sent_melody && level == s_sent_level && drum == s_sent_drum &&
      effect == s_sent_effect)
    return;

  s_sent_melody = melody;
  s_sent_level = level;
  s_sent_drum = drum;
  s_sent_effect = effect;
  play_nucleo_f031k6_sound(melody, level, drum, effect);
}

/* 16 bit xorshift. Its own, as the game's generator isn't interrupt safe. */
static uint16_t s_random(void) {
  s_noise ^= s_noise << 7;
  s_noise ^= s_noise >> 9;
  s_noise ^= s_noise << 8;

  return s_noise;
}

static uint16_t s_random_pitch(uint16_t low) {
  return low + (s_random() & DRUM_NOISE_SPAN_HZ);
}

/* the drum's pitch at this moment, or 0 if none is sounding */
static uint16_t s_drum(uint32_t now) {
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
  /* 0 to length - 1, without a division */
  uint16_t r = s_random() + (uint16_t)nucleo_f031k6_millis;

  return ((uint32_t)r * track->length) >> 16;
}

/* on to the note after this one; false at the end of a tune played once */
static bool s_next_note(void) {
  if (++s_note_index < s_current_track->phrases[s_phrase_index]->length)
    return true;
  s_note_index = 0;

  if (s_current_track->loop == MUSIC_SHUFFLE)
    s_phrase_index = s_random_phrase(s_current_track);
  else if (++s_phrase_index >= s_current_track->length) {
    s_phrase_index = 0;
    return s_current_track->loop;
  }

  return true;
}

bool music_muted(void) { return s_muted; }

void toggle_mute(void) { s_muted = !s_muted; }

void init_music(void) {
  s_current_track = 0;
  s_effect_frequency = 0;
  s_tempo_multiplier = TEMPO_NORMAL_PERCENT;

  init_nucleo_f031k6_sound();
}

void play_music(const music_track *track) {
  if (track == 0)
    return;

  __disable_irq();
  s_current_track = track;
  s_phrase_index = track->loop == MUSIC_SHUFFLE ? s_random_phrase(track) : 0;
  s_note_index = 0;
  s_beat_index = 0;
  s_note_start_time = s_beat_time = nucleo_f031k6_millis;
  __enable_irq();
}

void stop_music(void) { s_current_track = 0; }

void tick_music(void) {
  uint32_t now = nucleo_f031k6_millis;
  uint16_t melody = 0, drum = 0;
  uint8_t level = 0;

  if (s_effect_frequency && now >= s_effect_end_time)
    s_effect_frequency = 0;

  /* the tune carries on underneath an effect, so it stays in time */
  if (s_current_track) {
    uint32_t length = s_current_length();

    if (now - s_note_start_time >= length) {
      if (!s_next_note()) {
        s_current_track = 0;
        s_send(0, 0, 0, s_effect_frequency);
        return;
      }

      /* from when the last note should have ended, to stay on the beat */
      s_note_start_time += length;
      if (now - s_note_start_time >= LATE_MS)
        s_note_start_time = now;

      length = s_current_length();
    }

    /* each note fades out, then leaves a very short silence */
    uint32_t elapsed = now - s_note_start_time;
    if (elapsed + NOTE_GAP_MS < length) {
      uint32_t left = length - elapsed - NOTE_GAP_MS;

      melody = s_current_note() & PITCH_MASK;
      if (left <= NOTE_FADE_MS)
        level = left <= NOTE_FADE_MS / 2 ? 2 : 1;
    }

    drum = s_drum(now);
  }

  s_send(melody, level, drum, s_effect_frequency);
}

void play_sound_effect(uint32_t frequency, uint16_t duration) {
  if (frequency == 0)
    return;

  __disable_irq();
  s_effect_frequency = frequency;
  s_effect_end_time = nucleo_f031k6_millis + duration;
  __enable_irq();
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
