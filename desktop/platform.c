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
#include <st7735s.h>

#define WINDOW_SCALE 4 /* starting size; the window can be resized */
#define FRAME_MS 16u
#define SAMPLE_RATE 44100
#define VOLUME 1500     /* out of 32767 */
#define AUDIO_LEAD_MS 30 /* sound queued ahead, to avoid gaps */
#define AUDIO_MAX_MS 90

RCC_TypeDef desktop_rcc;
volatile uint32_t nucleo_f031k6_millis = 0;

static SDL_Window *s_window;
static SDL_Renderer *s_renderer;
static SDL_Texture *s_texture;
static SDL_AudioDeviceID s_audio;

/* what the LCD's own memory would hold, in its pixel format */
static uint16_t s_pixels[SCREEN_H][SCREEN_W];
static uint16_t s_x0, s_x1, s_y0, s_y1, s_x, s_y; /* drawing window */
static bool s_inverted = false;

static uint32_t s_frequency = 0, s_phase = 0, s_audio_ms = 0;
static uint8_t s_pressed = 0; /* key presses not yet read */
static bool s_god_wanted = false;
static uint32_t s_paused_ms = 0; /* time the game has spent paused by the page */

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

/* makes the samples for the time since the last call */
static void s_fill_audio(void) {
  uint32_t now = SDL_GetTicks();
  uint32_t ms = now - s_audio_ms;
  s_audio_ms = now;

  if (!s_audio)
    return;

  uint32_t queued_ms =
      SDL_GetQueuedAudioSize(s_audio) / (sizeof(int16_t) * SAMPLE_RATE / 1000);
  if (queued_ms == 0)
    ms += AUDIO_LEAD_MS;
  if (queued_ms > AUDIO_MAX_MS)
    return;
  if (ms > AUDIO_MAX_MS)
    ms = AUDIO_MAX_MS;

  int16_t samples[SAMPLE_RATE / 1000];
  for (; ms; ms--) {
    for (size_t i = 0; i < SDL_arraysize(samples); i++) {
      s_phase += s_frequency;
      if (s_phase >= SAMPLE_RATE)
        s_phase %= SAMPLE_RATE;

      samples[i] = !s_frequency                  ? 0
                   : s_phase < SAMPLE_RATE / 2 ? VOLUME
                                               : -VOLUME;
    }
    SDL_QueueAudio(s_audio, samples, sizeof(samples));
  }
}

void init_nucleo_f031k6_sound(void) {
  SDL_AudioSpec want = {0};
  want.freq = SAMPLE_RATE;
  want.format = AUDIO_S16SYS;
  want.channels = 1;
  want.samples = 512;

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
    s_audio = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);

  if (s_audio)
    SDL_PauseAudioDevice(s_audio, 0);
  else
    fprintf(stderr, "No sound: %s\n", SDL_GetError());
}

void play_nucleo_f031k6_sound(uint32_t frequency) {
  s_fill_audio(); /* finish the old note first */
  s_frequency = frequency;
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
  uint32_t note = s_frequency;
  s_frequency = 0;
  if (s_audio)
    SDL_ClearQueuedAudio(s_audio);

  while (s_page_paused()) {
    SDL_PumpEvents();
    SDL_Delay(30);
  }

  s_frequency = note;
  s_audio_ms = SDL_GetTicks();
  s_pressed = 0;
  s_paused_ms += SDL_GetTicks() - since;
}
#endif

/* the game calls this every loop, so it also updates the window and sound */
void nucleo_f031k6_delay(uint32_t ms) {
  static uint32_t last_frame = 0;
  uint32_t start = desktop_ticks();

  do {
#ifdef __EMSCRIPTEN__
    s_wait_while_paused();
#endif
    s_handle_events();
    s_fill_audio();

    if (SDL_GetTicks() - last_frame >= FRAME_MS) {
      last_frame = SDL_GetTicks();
      s_present();
    }

    SDL_Delay(1);
    nucleo_f031k6_millis = desktop_ticks();
  } while (nucleo_f031k6_millis - start < ms);
}

/* ------------------------------------------------------------------ input */

void init_io(void) {}

bool read_latest_input(input_status *status) {
  static uint8_t previous = 0;

  s_handle_events();
  nucleo_f031k6_millis = desktop_ticks();

  if (s_god_wanted) {
    s_god_wanted = false;
    if (god_can_open()) {
      play_nucleo_f031k6_sound(0);
      god_menu(s_window, s_renderer);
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
