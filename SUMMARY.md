# Microprocessors Project - Technical Summary

## Project Overview

A dungeon crawler for the STM32 Nucleo F031K6, developed for the TU857 Y2 Microprocessors (CMPU1013) coursework. The player explores a maze of rooms, collects coins, finds keys to reach new floors and avoids enemies that hunt through the maze.

**Author:** James Farrelly (C24402114)  

## Hardware

- **Microcontroller:** STM32 Nucleo F031K6 (ARM Cortex-M0, 32 KB flash, 4 KB SRAM)
- **Display:** ST7735S, 128x160, over SPI
- **Input:** 5 buttons, active low with internal pull-ups
- **Audio:** PWM tone output (TIM14)

### Wiring

| Signal | Pin |
|---|---|
| Display reset | PA3 |
| Display chip select | PA4 |
| Display SCK | PA5 |
| Display data/command | PA6 |
| Display MOSI | PA7 |
| Enter button | PA0 |
| Up button | PA8 |
| Down button | PA11 |
| Right button | PB4 |
| Left button | PB5 |
| Sound | PB1 |

## Gameplay

The values below are the defaults. All of them are set in `include/game_config.h`, which documents what each one does.

### Modes

| Mode | Coin chance per room | Time | Coin target | Enemies | Time lost per hit |
|---|---|---|---|---|---|
| Easy | 65% | 120 s | 10 | 1 | 3 s |
| Medium | 45% | 120 s | 15 | 2 | 5 s |
| Hard | 20% | 60 s | 15 | 5 | 8 s |
| Endless | 25% | None | None | Grows by floor | 1 coin |
| Random | 5-40% | 15-299 s | 1-50 | Random level | By level |

**Endless scaling:** each floor adds an enemy, up to `MAX_ENEMIES`. Speed, warning time, travel time, respawn time and penalty tighten until floor 5.

### Loop

1. Choose a mode from the menu.
2. Explore the floor, collecting coins and items.
3. Find the key, then take the exit stairs to a new floor.
4. Reach the coin target to win, or run out of time or lives to lose.

### Lives and streaks

- Three lives. Each hit costs one.
- A coin collected within 12 s of the last adds 3 s. In Endless, a streak of three restores a lost life.

### Items

Three per floor (two at Hard level), placed in dead ends where possible. Walking over one uses it.

| Item | Effect |
|---|---|
| Shield | Absorbs one hit |
| Hourglass | +15 s (not in Endless) |
| Freeze | Stops enemies for 5 s |
| Map | Reveals the minimap |
| Boots | Faster movement for 8 s |
| Lure | Draws enemies to where it was picked up for 8 s |
| Chest | A random item, slower movement, or a time (or coin) penalty |

## Software Architecture

### Scenes (`scenes.c`, `scenes/`)

- **Menu** (`menu_scene.c`): animated home menu, mode selection and help screen.
- **Game** (`game_scene.c`): main loop, pause menu (Resume, View map, Mute, Restart, Quit) with a reminder of the current objective, and the end screen.

### Floors and rooms (`rooms.c`)

- Each floor is a 5x5 maze (`MAP_SIZE`). Every room opens north or west, so all rooms are connected. Extra openings (35%) create loops.
- A room is a 3x3 grid of 42 px tiles: solid corners, an open centre and four arms that are either doorways or walls.
- The layout is stored as one bit per room for each of north doors, west doors, coins and visited rooms.
- The exit is placed at least three rooms from the player, and the key in a dead end where possible.
- The minimap shows your position, visited rooms, coins, items, enemies, the key and the exit.

### Special rooms (`room_types.c`)

| Room | Per floor | Effect |
|---|---|---|
| Treasure | 1 | Three coins at once |
| Shrine | 1 | Restores a lost life, and waits if you are at full health |
| Spikes | 2 | Spikes in the middle rise every few seconds and count as a hit |
| Web | 2 | Half speed across the middle |

Treasure rooms and shrines prefer dead ends and show on the minimap once visited. Enemies ignore spikes and webs.

### Enemies (`enemy.c`)

- Persistent hunters that spawn in a distant room and use a breadth-first search to reach the player.
- **Rushers** head straight for the player. **Ambushers** aim ahead of the player's movement.
- They blink, harmlessly, on entering your room, and never come in from two doors at once.
- `MAX_ENEMIES` (1-9) and `NUM_AMBUSHERS` set the numbers.

### Other modules

| File | Purpose |
|---|---|
| `character.c` | Time-based movement (25 ms per pixel) and a four-phase walk cycle |
| `items.c` | Item placement, pickup and timed effects |
| `status.c` | Lives, streaks and pop-up messages |
| `infobox.c` | Coin counter and timer at the bottom of the screen |
| `end_screen.c` | Animated win and loss screens with statistics |
| `help_screen.c` | Guide to the key, exit and items |
| `highscore.c` | Endless high score in the last flash page (`0x08007C00`) |
| `fx.c` | Spinning coin and sparkle |
| `backdrop.c` | Brickwork and flickering torches |
| `display.c`, `st7735s.c` | Drawing primitives, text and the LCD driver |
| `io.c` | Debounced button input (held, trigger and release) |
| `rand.c` | Random numbers, seeded from the ADC |
| `util.c` | Collision tests and number helpers |

### Hardware abstraction (`src/nucleo_f031k6/`)

`clock.c` (PLL and SysTick), `serial.c` (UART logging at 115200 baud), `sound.c` (PWM), `adc.c` and `common.c` (GPIO).

## Graphics

- Sprites are generated at compile time in `images_data.h`, so no image files or conversion step are needed.
- Sprites use a 4-bit palette and share identical rows to save flash.
- Only changed areas are redrawn. There is no frame buffer, as it would not fit in RAM.

## Audio

- One PWM channel, so one tone at a time.
- Tracks are built from reusable phrases and can loop, play once or shuffle.
- Drums are imitated by briefly interrupting the melody: a falling tone for the kick, and rapidly changing pitches for snare and hi-hat.
- Sound effects take priority over music.
- Music speeds up in four steps as time runs low (110% to 200%).
- Easy, Medium, Hard and Random each have a theme. Endless rotates through three by floor.

## Build System

- **PlatformIO:** `platform = ststm32`, `board = nucleo_f031k6`, `framework = cmsis`
- **Upload:** ST-Link
- **Environments:** `release`, and `debug` with serial logging
- **Makefile:** `build`, `upload`, `clean` and `init` (compilation database)

## Memory

| Build | Flash | RAM (static) |
|---|---|---|
| Release | 22,168 B | 464 B |
| Debug | 30,288 B | 592 B |

- No dynamic allocation: all state is static or on the stack.
- The last 1 KB flash page is reserved for the high score, leaving 31,744 B for firmware.
- Sizes were measured in December 2026 and will change with the code.

## Possible Future Work

- Best times for each timed mode
- DMA display updates
- Interrupt-driven audio for steadier drums

## Attribution

**Author:** James Farrelly (C24402114)  
**Course:** TU857 Y2 Microprocessors (CMPU1013), Technological University Dublin  
**Target:** STM32 Nucleo F031K6

*Last updated: December 2026*