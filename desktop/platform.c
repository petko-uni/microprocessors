/**
 * @file: desktop/platform.c
 * @desc: The hardware layer for a computer, using SDL2
 * @auth: James Farrelly (C24402114)
 *
 * Provides the same functions as src/nucleo_f031k6/, st7735s.c, io.c and
 * highscore.c, so the rest of the game is compiled unchanged:
 *   display - a 128x160 window standing in for the LCD
 *   sound   - a square wave, like the buzzer
 *   input   - the keyboard
 *   timing  - SDL's millisecond clock
 *   storage - the high score goes in a small file
 *
 * The web version (web/) is this file built with Emscripten: storage is the
 * browser's localStorage, and the page can pause the game.
 */

/* the game has its own main(), so SDL must not replace it */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <display.h>
#include <god.h>
#include <highscore.h>
#include <io.h>
#include <nucleo_f031k6/adc.h>
#include <nucleo_f031k6/clock.h>
#include <nucleo_f031k6/sound.h>
#include <music.h>
#include <st7735s.h>

#define WINDOW_SCALE 4 /* starting size; the window can be resized */
#define FRAME_MS 16u
#define SAMPLE_RATE 44100
#define VOLUME 1500     /* the tune's, out of 32767 */
#define DRUM_VOLUME 1200
#define EFFECT_VOLUME 1800
#define NUM_VOICES 3 /* tune, drums, effects */

RCC_TypeDef desktop_rcc;
volatile uint32_t nucleo_f031k6_millis = 0;

static SDL_Window *s_window;
static SDL_Renderer *s_renderer;
static SDL_Texture *s_texture;
/* what each voice should be playing */
static struct {
  uint16_t frequency, volume;
} s_voices[NUM_VOICES];
#ifndef __EMSCRIPTEN__
static SDL_AudioDeviceID s_audio;
static uint32_t s_phases[NUM_VOICES];
#endif

/* what the LCD's own memory would hold, in its pixel format */
static uint16_t s_pixels[SCREEN_H][SCREEN_W];
static uint16_t s_x0, s_x1, s_y0, s_y1, s_x, s_y; /* drawing window */
static bool s_inverted = false;

static uint8_t s_pressed = 0; /* key presses not yet read */
static bool s_god_wanted = false;
static uint32_t s_paused_ms = 0; /* time the game has spent paused by the page */
/* the game time the current run of ticks started at */
static uint32_t s_sound_batch = 0;

/* the game's clock, which stands still while the page has it paused */
uint32_t desktop_ticks(void) { return SDL_GetTicks() - s_paused_ms; }

static void s_fail(const char *what) {
  fprintf(stderr, "%s: %s\n", what, SDL_GetError());
  exit(1);
}

static void s_quit(void) {
  SDL_Quit();
  exit(0);
}

/* ----------------------------------------------------------------- events */

static uint8_t s_button_for(SDL_Scancode key) {
  switch (key) {
  case SDL_SCANCODE_RETURN:
  case SDL_SCANCODE_KP_ENTER:
  case SDL_SCANCODE_SPACE:
    return BUTTON_ENTER;
  case SDL_SCANCODE_RIGHT:
  case SDL_SCANCODE_D:
    return BUTTON_RIGHT;
  case SDL_SCANCODE_LEFT:
  case SDL_SCANCODE_A:
    return BUTTON_LEFT;
  case SDL_SCANCODE_UP:
  case SDL_SCANCODE_W:
    return BUTTON_UP;
  case SDL_SCANCODE_DOWN:
  case SDL_SCANCODE_S:
    return BUTTON_DOWN;
  default:
    return 0;
  }
}

static void s_handle_events(void) {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT)
      s_quit();
    if (event.type == SDL_KEYDOWN && !event.key.repeat) {
#ifndef __EMSCRIPTEN__ /* there's nothing to quit in a browser tab */
      if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE)
        s_quit();
#endif
      if (event.key.keysym.scancode == SDL_SCANCODE_LSHIFT ||
          event.key.keysym.scancode == SDL_SCANCODE_RSHIFT)
        s_god_wanted = true;
      s_pressed |= s_button_for(event.key.keysym.scancode);
    }
  }
}

/* ------------------------------------------------------------------ sound */

#ifdef __EMSCRIPTEN__
/*
 * The browser's own oscillators, one per voice. They run on its audio thread,
 * so a slow frame can't leave a hole in the sound.
 */
EM_JS(void, s_web_init, (void), {
  const Context = window.AudioContext || window.webkitAudioContext;
  if (!Context)
    return;
  const audio = new Context();

  /* where the page looks for it, to start it on the first tap or key */
  Module.SDL2 = Module.SDL2 || {};
  Module.SDL2.audioContext = audio;

  Module.voices = [0, 1, 2].map(function() {
    const tone = audio.createOscillator();
    const gain = audio.createGain();
    tone.type = 'square';
    gain.gain.value = 0;
    tone.connect(gain);
    gain.connect(audio.destination);
    tone.start();
    return { tone: tone, gain: gain };
  });

  document.addEventListener('visibilitychange', function() {
    if (document.hidden)
      audio.suspend();
    else
      audio.resume();
  });
});

EM_JS(void, s_web_voice, (int index, int frequency, int volume, int ahead), {
  const voice = Module.voices && Module.voices[index];
  if (!voice)
    return;
  let at = Module.SDL2.audioContext.currentTime;
  if (ahead < 0) /* silence now, dropping anything still to come */
    voice.gain.gain.cancelScheduledValues(at);
  else
    at += ahead / 1000;

  if (frequency)
    voice.tone.frequency.setValueAtTime(frequency, at);
  /* a few ms to get there, so it doesn't click */
  voice.gain.gain.setTargetAtTime(frequency ? volume / 32767 : 0, at, 0.003);
});
#else
/* runs on SDL's audio thread */
static void s_mix(void *unused, Uint8 *stream, int bytes) {
  (void)unused;
  int16_t *out = (int16_t *)stream;

  for (size_t i = 0; i < bytes / sizeof(*out); i++) {
    int sample = 0;

    for (int v = 0; v < NUM_VOICES; v++) {
      if (!s_voices[v].frequency)
        continue;
      s_phases[v] = (s_phases[v] + s_voices[v].frequency) % SAMPLE_RATE;
      sample += s_phases[v] < SAMPLE_RATE / 2 ? s_voices[v].volume
                                              : -s_voices[v].volume;
    }
    out[i] = (int16_t)sample;
  }
}
#endif

void init_nucleo_f031k6_sound(void) {
#ifdef __EMSCRIPTEN__
  s_web_init();
#else
  SDL_AudioSpec want = {0};
  want.freq = SAMPLE_RATE;
  want.format = AUDIO_S16SYS;
  want.channels = 1;
  want.samples = 512;
  want.callback = s_mix;

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
    s_audio = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);

  if (s_audio)
    SDL_PauseAudioDevice(s_audio, 0);
  else
    fprintf(stderr, "No sound: %s\n", SDL_GetError());
#endif
}

/* passes the voices on, or silence while the game is held up */
static void s_apply_voices(bool silent) {
#ifdef __EMSCRIPTEN__
  /* how far into this catch-up run the game is */
  int ahead = (int)(nucleo_f031k6_millis - s_sound_batch);
  if (ahead < 0)
    ahead = 0;

  for (int v = 0; v < NUM_VOICES; v++)
    s_web_voice(v, silent ? 0 : s_voices[v].frequency, s_voices[v].volume,
                silent ? -1 : ahead);
#else
  if (s_audio)
    SDL_PauseAudioDevice(s_audio, silent);
#endif
}

void play_nucleo_f031k6_sound(uint16_t melody, uint8_t level, uint16_t drum,
                              uint16_t effect) {
#ifndef __EMSCRIPTEN__
  SDL_LockAudioDevice(s_audio);
#endif
  s_voices[0].frequency = melody;
  /* each level is quieter, and the tune makes room for an effect */
  s_voices[0].volume = VOLUME >> (level + (effect != 0));
  s_voices[1].frequency = drum;
  s_voices[1].volume = DRUM_VOLUME;
  s_voices[2].frequency = effect;
  s_voices[2].volume = EFFECT_VOLUME;
#ifdef __EMSCRIPTEN__
  s_apply_voices(false);
#else
  SDL_UnlockAudioDevice(s_audio);
#endif
}

/* ----------------------------------------------------------------- screen */

static void s_present(void) {
  static uint32_t frame[SCREEN_H][SCREEN_W];

  for (int y = 0; y < SCREEN_H; y++)
    for (int x = 0; x < SCREEN_W; x++) {
      /* byte-swapped, with red in the low bits */
      uint16_t v = SDL_Swap16(s_pixels[y][x]);
      uint32_t r = v & 31, g = (v >> 5) & 63, b = v >> 11;

      uint32_t rgb = (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 |
                     (b << 3 | b >> 2);
      frame[y][x] = 0xff000000u | (s_inverted ? ~rgb : rgb);
    }

  SDL_UpdateTexture(s_texture, NULL, frame, sizeof(frame[0]));
  SDL_RenderClear(s_renderer);
  SDL_RenderCopy(s_renderer, s_texture, NULL, NULL);
  SDL_RenderPresent(s_renderer);
}

void init_st7735s(void) {
  if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
    s_fail("Could not start video");

#ifdef __EMSCRIPTEN__
  Uint32 flags = 0; /* the page stretches the canvas itself */
#else
  Uint32 flags = SDL_WINDOW_RESIZABLE;
#endif

  s_window = SDL_CreateWindow(
      "Dungeon Crawler", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      SCREEN_W * WINDOW_SCALE, SCREEN_H * WINDOW_SCALE, flags);
  if (!s_window)
    s_fail("Could not open a window");

  s_renderer = SDL_CreateRenderer(s_window, -1, 0);
  if (!s_renderer)
    s_fail("Could not create a renderer");

  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
  SDL_RenderSetLogicalSize(s_renderer, SCREEN_W, SCREEN_H); /* keep shape */

  s_texture = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING, SCREEN_W,
                                SCREEN_H);
  if (!s_texture)
    s_fail("Could not create the screen");
}

void st7735s_caset(uint16_t x1, uint16_t x2) {
  s_x0 = s_x = x1;
  s_x1 = x2;
}

void st7735s_raset(uint16_t y1, uint16_t y2) {
  s_y0 = s_y = y1;
  s_y1 = y2;
}

void st7735s_ramwr(void) {
  s_x = s_x0;
  s_y = s_y0;
}

void st7735s_bufw_beg(void) {}
void st7735s_bufw_end(void) {}

/* fills the window left to right, top to bottom, like the real controller */
void st7735s_bufw16(uint16_t data, size_t n) {
  while (n--) {
    if (s_x < SCREEN_W && s_y < SCREEN_H)
      s_pixels[s_y][s_x] = data;

    if (++s_x > s_x1) {
      s_x = s_x0;
      if (++s_y > s_y1)
        s_y = s_y0;
    }
  }
}

/* the game only sends inversion commands itself (the flash when hit) */
void st7735s_cmd(uint8_t cmd, uint8_t *data, size_t dataLen) {
  (void)data;
  (void)dataLen;

  if (cmd == ST7735S_CMD_INVON)
    s_inverted = true;
  else if (cmd == ST7735S_CMD_INVOFF)
    s_inverted = false;
}

/* ----------------------------------------------------------------- timing */

void init_nucleo_f031k6_pll(void) {}

void init_nucleo_f031k6_systick(void) {
  SDL_SetMainReady();
  if (SDL_Init(SDL_INIT_TIMER) != 0)
    s_fail("Could not start SDL");

  god_load_overrides();
}

#ifdef __EMSCRIPTEN__
/* the page is showing the controls, or the tab is hidden */
EM_JS(int, s_page_paused, (void), {
  return Module.paused || document.hidden ? 1 : 0;
});

static void s_wait_while_paused(void) {
  if (!s_page_paused())
    return;

  uint32_t since = SDL_GetTicks();
  s_apply_voices(true);

  while (s_page_paused()) {
    SDL_PumpEvents();
    SDL_Delay(30);
  }

  s_apply_voices(false);
  s_pressed = 0;
  s_paused_ms += SDL_GetTicks() - since;
}
#endif

/*
 * The game counts on going round its loop every millisecond, as on the board,
 * but a browser may only wake it every 4 to 30ms, and differently on each
 * phone. So the game's clock is stepped a millisecond at a time, and only
 * sleeps once it has caught up with the real one.
 */
#define MAX_LAG_MS 100 /* further behind than this: skip, don't catch up */

/* the game calls this every loop, so it also updates the window and sound */
void nucleo_f031k6_delay(uint32_t ms) {
  static uint32_t last_frame = 0;
  uint32_t start = nucleo_f031k6_millis;

  do {
    uint32_t behind = desktop_ticks() - nucleo_f031k6_millis;
    if (behind > MAX_LAG_MS)
      nucleo_f031k6_millis = desktop_ticks();
    else if (behind == 0) {
      /* caught up: the only place the browser or the system gets a turn */
#ifdef __EMSCRIPTEN__
      s_wait_while_paused();
#endif
      /* drawing can wait for the browser too, so it is done from here */
      if (SDL_GetTicks() - last_frame >= FRAME_MS) {
        last_frame = SDL_GetTicks();
        s_present();
      }
      SDL_Delay(1);
      s_sound_batch = nucleo_f031k6_millis;
      continue;
    }

    nucleo_f031k6_millis++;
    s_handle_events();
    tick_music(); /* the board does this from SysTick */

    /* a device that never catches up still has to show something */
    if (SDL_GetTicks() - last_frame >= MAX_LAG_MS) {
      last_frame = SDL_GetTicks();
      s_present();
    }
  } while (nucleo_f031k6_millis == start ||
           nucleo_f031k6_millis - start < ms);
}

/* ------------------------------------------------------------------ input */

void init_io(void) {}

bool read_latest_input(input_status *status) {
  static uint8_t previous = 0;

  s_handle_events();

  if (s_god_wanted) {
    s_god_wanted = false;
    if (god_can_open()) {
      s_apply_voices(true);
      god_menu(s_window, s_renderer);
      s_apply_voices(false);
#ifdef __EMSCRIPTEN__
      god_save_settings();
#endif
      s_pressed = 0;
    }
  }

  const Uint8 *keys = SDL_GetKeyboardState(NULL);
  uint8_t held = s_pressed; /* so a very quick tap still counts */
  for (int key = 0; key < SDL_NUM_SCANCODES; key++)
    if (keys[key])
      held |= s_button_for((SDL_Scancode)key);
  s_pressed = 0;

  status->held = held;
  status->trigger = held & ~previous;
  status->release = previous & ~held;
  previous = held;

  return held != 0;
}

bool any_movement_input(const input_status *const status) {
  return (status->held &
          (BUTTON_RIGHT | BUTTON_LEFT | BUTTON_UP | BUTTON_DOWN)) != 0;
}

/* ------------------------------------------------------------- high score */

#ifdef __EMSCRIPTEN__
EM_JS(int, s_load, (int floor), {
  try {
    const key = floor ? 'dungeonCrawler.bestFloor' : 'dungeonCrawler.highscore';
    const value = parseInt(localStorage.getItem(key), 10);
    return value > 0 && value <= 0xffff ? value : 0;
  } catch (e) { /* storage blocked: no high score */
    return 0;
  }
});

EM_JS(void, s_store, (int score, int floor), {
  try {
    localStorage.setItem('dungeonCrawler.highscore', score);
    localStorage.setItem('dungeonCrawler.bestFloor', floor);
  } catch (e) {
  }
});

uint16_t highscore_get(void) { return (uint16_t)s_load(0); }

uint16_t highscore_floor(void) { return (uint16_t)s_load(1); }

void highscore_submit(uint16_t score, uint16_t floor) {
  uint16_t best = highscore_get(), deepest = highscore_floor();

  /* no cheated high scores, including from settings saved last time */
  if (god_used() || god_settings_saved() || (score <= best && floor <= deepest))
    return;

  s_store(score > best ? score : best, floor > deepest ? floor : deepest);
}
#else
static const char *s_score_path(void) {
  static char path[1024];

  if (!path[0]) {
    char *folder = SDL_GetPrefPath("JamesFarrelly", "DungeonCrawler");
    snprintf(path, sizeof(path), "%shighscore.txt", folder ? folder : "");
    SDL_free(folder);
  }

  return path;
}

/* "score floor"; older files have the score alone */
static uint16_t s_read_score(int which) {
  unsigned value[2] = {0, 0};
  FILE *file = fopen(s_score_path(), "r");

  if (file) {
    if (fscanf(file, "%u %u", &value[0], &value[1]) < 1)
      value[0] = 0;
    fclose(file);
  }

  return value[which] > UINT16_MAX ? 0 : (uint16_t)value[which];
}

uint16_t highscore_get(void) { return s_read_score(0); }

uint16_t highscore_floor(void) { return s_read_score(1); }

void highscore_submit(uint16_t score, uint16_t floor) {
  uint16_t best = highscore_get(), deepest = highscore_floor();
  if (god_used() || (score <= best && floor <= deepest)) /* no cheating */
    return;

  FILE *file = fopen(s_score_path(), "w");
  if (file) {
    fprintf(file, "%u %u\n", score > best ? score : best,
            floor > deepest ? floor : deepest);
    fclose(file);
  }
}
#endif

/* ------------------------------------------------- random seed and logging */

void init_nucleo_f031k6_adc(void) {}

uint32_t read_nucleo_f031k6_adc(void) {
  return (uint32_t)SDL_GetPerformanceCounter();
}

#ifndef _WIN32
char *itoa(int value, char *buffer, int base) {
  (void)base;
  sprintf(buffer, "%d", value);
  return buffer;
}
#endif

