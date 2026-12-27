# Micro Processors Project

All code from the TU857 Y2 microprocessors project (CMPU1013)

**A dungeon crawler game for the STM32 Nucleo F031K6 with an ST7735S display.**

Explore a maze of rooms, collect coins, find the key, take the stairs to the next floor, and stay out of reach of the shadows that hunt you.

- Five modes: Easy, Medium, Hard, Endless and Random
- Procedurally generated floors with a minimap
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

### Not using VSCode?

Run `make init` once to generate the data your editor needs for IntelliSense.