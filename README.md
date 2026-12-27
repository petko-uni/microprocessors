# Micro Processors Project

All code from the TU857 Y2 microprocessors project (CMPU1013)

**A dungeon crawler game for the STM32 Nucleo F031K6 with an ST7735S display.**

Explore a maze of rooms, collect coins, find the key, take the stairs to the next floor, and stay out of reach of the shadows that hunt you.

- Five modes: Easy, Medium, Hard, Endless and Random
- Procedurally generated floors with a minimap
- A map item that opens the whole floor, hallways and all. It can be reopened from the pause menu until you take the stairs
- Enemies that path through the maze to find you
- Seven pickups, three lives and coin streaks
- Treasure, shrine, spike trap and web rooms
- Music for each mode with a simulated drum beat, plus sound effects
- Endless high score saved to flash

📖 **For detailed technical documentation, see [SUMMARY.md](SUMMARY.md)**

## How to play

| Button | In menus | In game |
|---|---|---|
| Up / Down / Left / Right | Change option | Move |
| Enter | Select | Pause |
| Down (home menu) | Help screen | |

- **Win** (Easy, Medium, Hard, Random): collect the target number of coins before the time runs out.
- **Lose:** run out of time or lives.
- **Endless:** no timer and no target. Collect as many coins as you can before losing all three lives.
- **Next floor:** find the key, then walk onto the exit stairs.

## Changing the game

Difficulty, enemies, maze size, items, lives, timings, sounds and colours are all in [include/game_config.h](include/game_config.h), with a note on what each setting does. Edit, rebuild and upload. Unsafe values stop the build with a message.

## Building

There are two targets: `release` and `debug`. Debug builds are very slow.

This project uses PlatformIO, with a Makefile to make things easier:

- Build: `make build` (or `make build TGT=debug`)
- Upload to a board: `make upload`
- Clean: `make clean`

The last 1 KB of flash holds the high score, so the firmware must stay under 31,744 bytes.

## Playing on a computer

The same game builds for Windows, macOS and Linux using SDL2. Install a C compiler, make and SDL2:

- Ubuntu or Debian: `sudo apt install build-essential libsdl2-dev`
- macOS: `xcode-select --install`, then `brew install sdl2`
- Windows: install [MSYS2](https://www.msys2.org), then in its UCRT64 terminal run `pacman -S make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2`

Then run `make play` (or `make desktop` to build only). Add `DEBUG=1` for logging, after `make -C desktop clean`.

| Key | Button |
|---|---|
| Arrows or WASD | Up, Down, Left, Right |
| Enter or Space | Enter |
| Esc | Quit |

Everything in `src/` and `include/` is shared. Only the hardware layer differs: `desktop/platform.c` replaces the board drivers (`src/nucleo_f031k6/`, `st7735s.c`, `io.c` and `highscore.c`). A new hardware function needs a version in both.

### Not using VSCode?

Run `make init` to generate what clangd needs, and again after adding or removing source files. It writes two files:

- `compile_commands.json` (from PlatformIO) for the game code and board drivers
- `desktop/compile_commands.json` for the computer version. `make -C desktop compiledb` writes only this one

clangd uses the one nearest to each file, so don't set `--compile-commands-dir`. Do pass `--query-driver=**/arm-none-eabi-gcc*,**/gcc*` so it can find the ARM headers.

### Text and fonts

Text is drawn by `src/text.c`, in capitals. In `include/game_config.h`, `TITLE_STYLE` and `HUD_STYLE` pick how headings and the info box look, from the styles in `include/font5x7.h` (bold, two-tone, slant and the second set of digits), plus `TEXT_HEAVY`, the face in `src/font_heavy.inc` used on the mode select screen, and `FONT_LOWERCASE 1` brings back lower case for about 150 bytes. Glyphs are in `src/font_main.inc` (a byte per column) and `src/font_digits.inc` (drawn row by row).

### Your own settings (computer only)

To change settings without editing `include/game_config.h`, copy `desktop/overrides.example.cfg` to `desktop/overrides.cfg`, put your changes in it and start the game. No rebuild is needed.

```
PLAYER_MOVE_MS = 15
MAP_SIZE       = 8
SHADOW_COLOUR  = COLOUR_PURPLE
EASY_ITEM_TABLE = SHIELD, SHIELD, MAP, MAP, MAP, MAP, BOOTS, FREEZE
```

Any name from `game_config.h` works, and lines can be pasted straight from it. Values are numbers, `RGB(r, g, b)`, colour or note names, or another setting's name, but not sums. Mistakes and out of range values are reported in the terminal. To use a different file, run `DUNGEON_CONFIG=path make play` with a full path.

### God mode (computer only)

Press **Shift** while playing to open a menu. The game waits while it is open.

- **Player:** invincibility, lives, coins, time, stop the timer, speed, the key
- **Items:** give yourself one, place one in the room, clear the floor, how long effects last
- **Enemies:** freeze, spawn, remove, how many, speed
- **Map:** teleport, change floor, open or close doors, change the room's type, move the key or exit, floor size
- **Item spawn tables:** what each difficulty and the chest can produce
- **All settings:** every number in `include/game_config.h`

Arrows move and change values (Ctrl for 10 at a time, PgUp/PgDn for 100), Enter picks, Backspace goes back, Shift closes. On a setting, Enter puts its default back.

God mode goes well past the board's limits: floors up to 16x16, 200 enemies, 200 items, 999 lives, coins and seconds. What is still capped is what would not fit on the 128x160 screen, or would crash or freeze the game.

Changes last until you quit; nothing is written to the files. Once the menu has been opened, that run's score isn't saved as a high score.

New numbers added to `game_config.h` appear in the menu on the next build. A new table or array that is built from a setting may also need a change in `desktop/god/`.
