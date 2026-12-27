/**
 * @file: game_config.h
 * @desc: Every gameplay, timing, sound and theme setting, in one place
 * @auth: James Farrelly (C24402114)
 *
 * Change a value, rebuild and upload. Units are in the names: _MS is
 * milliseconds, _S is seconds, _PERCENT is 0 to 100. Settings with a hard
 * limit are checked when compiling, so a bad value fails the build.
 *
 * Contents: 1 modes, 2 enemies, 3 maze and special rooms, 4 player, 5 items, 6 lives and
 * streaks, 7 audio, 8 animation and feedback, 9 input, 10 colours.
 *
 * Not here: screen layout positions, sprite art (images_data.h), music notes
 * (music_tracks.c), on-screen text (strings.h), pins and other hardware detail.
 */

#ifndef GAME_CONFIG_H_
#define GAME_CONFIG_H_

#include <colours.h> /* IWYU pragma: keep */
#include <config_types.h>
#include <font5x7.h> /* IWYU pragma: keep */
#include <notes.h>   /* IWYU pragma: keep */

/* turns a number setting into text, for messages that quote it */
#define CONFIG_TEXT_(x) #x
#define CONFIG_TEXT(x) CONFIG_TEXT_(x)

/* =========================================================================
 * 1. Game modes
 *
 * For Easy, Medium and Hard:
 *   COIN_PERCENT  chance each room on a floor holds a coin. Higher means
 *                 coins are easier to find. A floor always has at least one.
 *   TIME_S        time limit, 1 to 255.
 *   COIN_TARGET   coins needed to win, 1 to 255.
 * The words under each mode on the menu ("Lots of coins," and so on) are in
 * strings.h and do not change by themselves.
 * ========================================================================= */
#define EASY_COIN_PERCENT 65
#define EASY_TIME_S 90
#define EASY_COIN_TARGET 10

#define MEDIUM_COIN_PERCENT 55
#define MEDIUM_TIME_S 120
#define MEDIUM_COIN_TARGET 12

#define HARD_COIN_PERCENT 20
#define HARD_TIME_S 120
#define HARD_COIN_TARGET 12

/* Endless has no time limit and no target, only a coin chance. */
#define ENDLESS_COIN_PERCENT 25

/*
 * Random mode picks each value between its MIN and MAX (both included) when
 * the game starts. The enemy difficulty is also picked from Easy to Hard.
 * A MIN must not be more than its MAX. TIME_S and COIN_TARGET must be at
 * least 1; COIN_TARGET at most 255.
 */
#define RANDOM_COIN_PERCENT_MIN 5
#define RANDOM_COIN_PERCENT_MAX 40
#define RANDOM_TIME_S_MIN 15
#define RANDOM_TIME_S_MAX 299
#define RANDOM_COIN_TARGET_MIN 1
#define RANDOM_COIN_TARGET_MAX 50

/* =========================================================================
 * 2. Enemies
 * ========================================================================= */

/*
 * The most enemies that can ever be alive, 1 to 9. Hard uses all of them,
 * Medium half (rounded down) and Endless works up to this many. Each one
 * costs a little RAM.
 */
#define MAX_ENEMIES 5

/*
 * How many of MAX_ENEMIES are ambushers (red outline), which aim ahead of
 * where you are walking. The rest are rushers, which head straight at you.
 * Ambushers are the LAST ones to appear: with 5 enemies and 2 ambushers you
 * only meet one once 4 are alive, so Easy and Medium never see them.
 * 0 to MAX_ENEMIES.
 */
#define NUM_AMBUSHERS 2

/*
 * Boss settings for Endless mode.
 */
#define BOSS_FLOOR_EVERY 3     /* Endless floors with a boss; 0 turns it off */
#define BOSS_EDGE COLOUR_RED   /* the boss's outline */

/*
 * Settings for each difficulty:
 *   COUNT       enemies alive at once, at most MAX_ENEMIES. 0 turns them off.
 *   MOVE_MS     time per pixel, 1 to 255. LOWER IS FASTER. The player takes
 *               PLAYER_MOVE_MS per pixel.
 *   PENALTY_S   seconds lost when hit, 0 to 255. With no timer (Endless) a
 *               hit takes one coin instead, whatever this is.
 *   WAIT_MS     blinking warning before a new arrival can move or hurt you.
 *   HOP_MS      time to cross a room you are not in. Lower means they catch
 *               up with you sooner.
 *   RESPAWN_MS  delay before enemies appear on a new floor, or come back
 *               after hitting you.
 * The three times can be up to 65535.
 */
#define EASY_ENEMY_COUNT 1
#define EASY_ENEMY_MOVE_MS 90
#define EASY_ENEMY_PENALTY_S 3
#define EASY_ENEMY_WAIT_MS 1200
#define EASY_ENEMY_HOP_MS 4500
#define EASY_ENEMY_RESPAWN_MS 10000

#define MEDIUM_ENEMY_COUNT (MAX_ENEMIES / 2)
#define MEDIUM_ENEMY_MOVE_MS 65
#define MEDIUM_ENEMY_PENALTY_S 5
#define MEDIUM_ENEMY_WAIT_MS 900
#define MEDIUM_ENEMY_HOP_MS 3200
#define MEDIUM_ENEMY_RESPAWN_MS 8000

#define HARD_ENEMY_COUNT MAX_ENEMIES
#define HARD_ENEMY_MOVE_MS 50
#define HARD_ENEMY_PENALTY_S 8
#define HARD_ENEMY_WAIT_MS 800
#define HARD_ENEMY_HOP_MS 2500
#define HARD_ENEMY_RESPAWN_MS 7000

/*
 * Endless ignores the three tables above. Floor 1 has one enemy with the BASE
 * values, and every new floor adds one enemy (up to MAX_ENEMIES). Each floor
 * also applies the STEP values, until ENDLESS_RAMP_FLOORS steps have been
 * applied. So the final speed is
 *   ENDLESS_BASE_MOVE_MS - ENDLESS_RAMP_FLOORS * ENDLESS_STEP_MOVE_MS
 * (50 with the values below), and the same for the others. A result below
 * zero fails the build.
 */
#define ENDLESS_RAMP_FLOORS 4
#define ENDLESS_BASE_MOVE_MS 90
#define ENDLESS_STEP_MOVE_MS 10 /* faster by this much */
#define ENDLESS_BASE_PENALTY_S 3
#define ENDLESS_STEP_PENALTY_S 1 /* harsher by this much */
#define ENDLESS_BASE_WAIT_MS 1200
#define ENDLESS_STEP_WAIT_MS 100 /* shorter by this much */
#define ENDLESS_BASE_HOP_MS 4500
#define ENDLESS_STEP_HOP_MS 500
#define ENDLESS_BASE_RESPAWN_MS 10000
#define ENDLESS_STEP_RESPAWN_MS 750

/*
 * Ambusher aim, in pixels. It targets AMBUSH_LEAD ahead of you, and goes
 * straight for you once it is within AMBUSH_CLOSE (measured across plus down).
 */
#define AMBUSH_LEAD 20
#define AMBUSH_CLOSE (2 * AMBUSH_LEAD)

/* =========================================================================
 * 3. Maze and floors
 * ========================================================================= */

/*
 * Rooms along each side of a floor, 2 to 8. Above 6 the minimap overlaps the
 * right-hand torch.
 */
#define MAP_SIZE 6

/*
 * LOOP_PERCENT: chance a room opens both north and west. Higher gives more
 * routes and loops (easier to escape); 0 gives a maze with one route between
 * any two rooms.
 * NORTH_PERCENT: when it opens only one way, the chance that way is north.
 * Far from 50 makes long straight runs.
 */
#define LOOP_PERCENT 35
#define NORTH_PERCENT 50

/*
 * Least number of rooms (across plus down) between you and a new enemy or the
 * exit. At most MAP_SIZE, or MAP_SIZE - 1 if MAP_SIZE is odd.
 */
#define SPAWN_DISTANCE 3

/*
 * Attempts at putting the key in a dead end before any room will do, 0 to 255.
 */
#define KEY_TRIES 12

/* The "Floor N" screen between floors */
#define FLOOR_BANNER_MS 600 /* how long it stays after the jingle */
#define JINGLE_NOTE_1 C5    /* three rising notes, names from notes.h */
#define JINGLE_NOTE_2 E5
#define JINGLE_NOTE_3 G5
#define JINGLE_NOTE_MS 130 /* length of each */

/*
 * The wipe between rooms. WIPE_STEP is the pixels cleared at a time and must
 * divide into 128. The wipe takes about (128 / WIPE_STEP) * WIPE_DELAY_MS.
 */
#define WIPE_STEP 8
#define WIPE_DELAY_MS 8

/*
 * Special rooms per floor. 0 turns a type off. Together they must leave room
 * for you, the key, the exit and one coin (MAP_SIZE * MAP_SIZE - 4).
 *   TREASURE  a pile of coins, usually in a dead end
 *   SHRINE    gives back a lost life, usually in a dead end
 *   SPIKE     spikes in the middle rise and fall; being on them when they
 *             rise counts as a hit
 *   WEB       you walk slower across the middle
 */
#define TREASURE_ROOMS 1
#define SHRINE_ROOMS 1
#define SPIKE_ROOMS 2
#define WEB_ROOMS 2

#define ROOM_PLACE_TRIES 12 /* attempts at finding the right kind of spot */
#define TREASURE_COINS 3    /* 1 to 99 */

/*
 * One spike cycle: down (safe), tips showing (still safe), then up. Crossing
 * takes about 40 * PLAYER_MOVE_MS, so DOWN + WARNING must be longer than that.
 * The three together must be under 65000.
 */
#define SPIKE_DOWN_MS 1500u
#define SPIKE_WARNING_MS 500u
#define SPIKE_UP_MS 900u

/* Eighths added to your time per pixel on a web: 8 is half speed */
#define WEB_SLOW_EIGHTHS 8

/* the last seconds: the timer flashes and ticks */
#define LOW_TIME_S 10
#define LOW_TIME_NOTE A5
#define LOW_TIME_BEEP_MS 60

/* Easter eggs */
#define FRIEND_STILL_MS 10000u /* stand still this long: a shadow is friendly */
#define LUCKY_COINS 13         /* Endless: shadows turn pink on this many */
#define SECRET_PUSH_MS 2000u   /* lean on the cracked wall this long */
#define SECRET_COINS 5         /* what is behind it */
#define SECRET_SHOW_MS 1200u   /* how long you see the hoard */

/* =========================================================================
 * 4. Player
 * ========================================================================= */

/*
 * Time per pixel, 1 to 170. LOWER IS FASTER. 25 is 40 pixels a second.
 */
#define PLAYER_MOVE_MS 25u

/* Pixels walked per animation frame. Lower makes the legs move quicker. */
#define PLAYER_STEPS_PER_FRAME 4

/* Where a new game starts, in the middle room (pixels, top left corner) */
#define PLAYER_START_X 50
#define PLAYER_START_Y 50

/* Distance from the edge when coming into a room, at least 1 */
#define ENTRY_GAP 5

/* =========================================================================
 * 5. Items
 * ========================================================================= */

/* Items placed on each floor, at least 1. Hard can't have more than others. */
#define ITEMS_PER_FLOOR 3 /* Easy, Medium */
#define HARD_ITEMS_PER_FLOOR 2

/* Attempts at putting each item in a dead end, 1 to 255 */
#define ITEM_PLACE_TRIES 12

/* How long effects last, up to 65535 */
#define FREEZE_MS 5000u /* enemies stop and can't hurt you */
#define BOOTS_MS 8000u  /* you run faster */
#define SLOW_MS 8000u   /* bad chest: you walk slower */
#define LURE_MS 8000u   /* enemies go to where you picked it up */
#define EFFECT_WARNING_MS 1500u /* the icon flickers this long before ending */

/*
 * Speed changes, in eighths added to or taken from the time per pixel.
 * With boots the time is BOOTS_INTERVAL_EIGHTHS / 8 of normal (5 is about
 * 1.6 times as fast). When slowed, SLOW_EXTRA_EIGHTHS / 8 is added (4 makes
 * each step take half as long again).
 */
#define BOOTS_INTERVAL_EIGHTHS 5
#define SLOW_EXTRA_EIGHTHS 4

#define HOURGLASS_BONUS_S 15 /* time added, 0 to 255 */
#define CHEST_PENALTY_S 10   /* time a bad chest takes, 0 to 255 */

/*
 * What a floor can hold. Each list has ITEM_TABLE_SIZE entries and one is
 * picked at random per item, so listing an item twice makes it twice as
 * likely. In Endless, floor 1 uses the Easy list, floor 2 Medium and later
 * floors Hard (with HARD_ITEMS_PER_FLOOR from then on), and any hourglass
 * becomes a freeze.
 * Names: ITEM_SHIELD, ITEM_HOURGLASS, ITEM_FREEZE, ITEM_MAP, ITEM_BOOTS,
 * ITEM_LURE, ITEM_CHEST.
 */
#define ITEM_TABLE_SIZE 8

#define EASY_ITEM_TABLE                                                        \
  ITEM_SHIELD, ITEM_SHIELD, ITEM_SHIELD, ITEM_HOURGLASS, ITEM_HOURGLASS,       \
      ITEM_MAP, ITEM_BOOTS, ITEM_FREEZE
#define MEDIUM_ITEM_TABLE                                                      \
  ITEM_SHIELD, ITEM_SHIELD, ITEM_HOURGLASS, ITEM_FREEZE, ITEM_MAP, ITEM_BOOTS, \
      ITEM_LURE, ITEM_CHEST
#define HARD_ITEM_TABLE                                                        \
  ITEM_SHIELD, ITEM_HOURGLASS, ITEM_FREEZE, ITEM_FREEZE, ITEM_LURE,            \
      ITEM_BOOTS, ITEM_CHEST, ITEM_CHEST

/*
 * What opening a chest gives, also ITEM_TABLE_SIZE entries. As well as the
 * items (not ITEM_CHEST), use CHEST_SLOW or CHEST_PENALTY for bad results.
 */
#define CHEST_SLOW ITEM_CHEST
#define CHEST_PENALTY ITEM_NONE
#define CHEST_TABLE                                                            \
  ITEM_SHIELD, ITEM_HOURGLASS, ITEM_FREEZE, ITEM_MAP, ITEM_BOOTS, CHEST_SLOW,  \
      CHEST_SLOW, CHEST_PENALTY

/* =========================================================================
 * 6. Lives and coin streaks
 * ========================================================================= */

/* Hits you can take, 1 to 9. Hearts run along the bottom left wall. */
#define MAX_LIVES 3

/* Time to get the next coin and keep a streak going, up to 65535 */
#define STREAK_WINDOW_MS 12000u
/* Timed modes: seconds added by each streak coin after the first, 0 to 9 */
#define STREAK_BONUS_S 3
/* Endless: coins in a streak that win back a lost life */
#define STREAK_FOR_LIFE 3

/* How long "Ouch!", "Key!" and other messages cover the info box */
#define MESSAGE_MS 1200u

/* =========================================================================
 * 7. Audio
 *
 * Notes are names from notes.h (C4, E5, G5 ...) or a frequency in Hz.
 * ========================================================================= */
#define MOVE_SOUND_NOTE C5 /* moving up or down a menu */
#define MOVE_SOUND_MS 50
#define SELECT_SOUND_NOTE G5 /* choosing Play or a pause option */
#define SELECT_SOUND_MS 100
#define START_SOUND_NOTE C5 /* choosing on the mode screen, and pausing */
#define START_SOUND_MS 500
#define COIN_SOUND_NOTE E5
#define COIN_SOUND_MS 150
#define KEY_SOUND_NOTE G5
#define KEY_SOUND_MS 200
#define HIT_SOUND_NOTE C4
#define SHIELD_SOUND_NOTE G5 /* a shield blocking a hit */
#define HIT_SOUND_MS 300     /* length of both */
#define GOOD_ITEM_SOUND_NOTE E5
#define BAD_ITEM_SOUND_NOTE C4
#define ITEM_SOUND_MS 200

/*
 * Music speeds up as the timer runs down. Speeds are percentages: 100 is
 * normal, 200 is double. LOW_1 to LOW_4 are the remaining seconds below which
 * each faster speed starts, and must get smaller from 1 to 4.
 */
#define TEMPO_NORMAL_PERCENT 100 /* also used when there is no timer */
#define TEMPO_LOW_1_S 30
#define TEMPO_LOW_1_PERCENT 110
#define TEMPO_LOW_2_S 20
#define TEMPO_LOW_2_PERCENT 125
#define TEMPO_LOW_3_S 10
#define TEMPO_LOW_3_PERCENT 150
#define TEMPO_LOW_4_S 5
#define TEMPO_LOW_4_PERCENT 200

/* Silence at the end of each note, so repeated notes sound separate */
#define NOTE_GAP_MS 8u
#define NOTE_FADE_MS 40u

/*
 * Drums, imitated on the buzzer. The kick is a falling tone; the snare and
 * hi-hat are random pitches from LOW_HZ up to LOW_HZ + DRUM_NOISE_SPAN_HZ.
 * A longer MS gives a heavier drum that covers more of the melody.
 */
#define KICK_MS 22u
#define KICK_START_HZ 180u
#define KICK_FALL_HZ 4u /* drop per ms; KICK_MS * this stays below start */
#define SNARE_MS 18u
#define SNARE_LOW_HZ 600u
#define HAT_MS 4u
#define HAT_LOW_HZ 4000u
#define DRUM_NOISE_SPAN_HZ 0x7ffu /* one less than a power of two */

/* =========================================================================
 * 8. Animation and feedback
 *
 * A _SHIFT value is a power of two: each phase lasts 2^SHIFT milliseconds,
 * so 7 is 128 ms and one more doubles it.
 * ========================================================================= */

/* screen flash when hit */
#define FLASH_PHASE_SHIFT 6 /* length of each on or off phase */
#define FLASH_COUNT 3       /* number of flashes */

#define WAVER_SPEED_SHIFT 7  /* enemy tails wave */
#define SPAWN_BLINK_SHIFT 7  /* a new enemy blinks */
#define EFFECT_FLICKER_SHIFT 7 /* an effect about to end flickers */

/* spinning coin and pickup sparkle */
#define COIN_FRAME_MS 110u /* lower spins faster */
#define SPARK_STEP_MS 50u
#define SPARK_STEPS 5   /* how many moves before the sparks vanish */
#define SPARK_SPACING 3 /* pixels per move: more spreads them wider */

#define TORCH_INTERVAL_MS 110u /* lower flickers faster */

/* home menu */
#define STAR_INTERVAL_MS 60u   /* one star changes this often */
#define PLAY_BLINK_MS 500u     /* ">Play<" blinks */
#define WALK_INTERVAL_MS 40u   /* per pixel walked by the hero */
#define WALK_STRIDE 4          /* pixels per animation frame */

/* mode select: embers, and the scene under each mode's description. The
 * _MS values are per pixel moved: lower is faster */
#define EMBER_MS 50u
#define SCENE_EASY_MS 60u
#define SCENE_MEDIUM_MS 40u
#define SCENE_HARD_MS 20u
#define SCENE_ENDLESS_MS 30u
#define RANDOM_STYLE_MS 250u /* how often "Random" changes its lettering */

#define HELP_FRAME_MS 30u /* help screen: per step of a scene */

/* win and lose screens */
#define DANCE_MS 220u     /* per pose of the hero */
#define SPARKLE_MS 900u   /* between sparkles around the coin */

/* text. 0 draws everything in capitals and saves flash */
#define FONT_LOWERCASE 0
/* styles from font5x7.h, added with |, or TEXT_PLAIN */
#define TITLE_STYLE TEXT_TWO_TONE /* headings */
#define HUD_STYLE TEXT_DIGITS                   /* coins and timer */

/* =========================================================================
 * 9. Input
 * ========================================================================= */

/*
 * A button must hold steady this long to count. Raise it if one press
 * registers twice, lower it if buttons feel slow.
 */
#define DEBOUNCE_MS 15u

/* =========================================================================
 * 10. Colours
 *
 * Use any COLOUR_ name from colours.h, or RGB16(red, green, blue) with each
 * part 0 to 255. Raw 0x.... values are the panel's own 16-bit format, with
 * red and blue swapped and the two bytes swapped, so RGB16 is easier.
 * ========================================================================= */

/* minimap */
#define MAP_BORDER 0x55ad  /* frame: light grey */
#define MAP_UNSEEN 0xe739  /* not visited: dim grey */
#define MAP_VISITED 0x86ca /* visited: blue, much darker than the coin gold */
#define MAP_COIN COLOUR_GOLD
#define MAP_ENEMY COLOUR_RED
#define MAP_ITEM 0xe0ff /* cyan */
#define MAP_HERE 0xe007 /* you: bright green */
#define MAP_KEY COLOUR_WHITE
#define MAP_EXIT 0x1ff8 /* magenta */
#define MAP_SHRINE COLOUR_PINK
#define SHRINE_COLOUR COLOUR_PINK

#define LOCKED_COLOUR COLOUR_SILVER /* exit before you have the key */

/* enemies: black body with a coloured outline */
#define SHADOW_COLOUR COLOUR_BLACK
#define CHASER_EDGE 0x4861   /* rushers: dim purple */
#define AMBUSHER_EDGE 0xed28 /* ambushers: dim crimson */
#define FROZEN_EDGE 0x67fc   /* ice blue */
#define EYE_COLOUR COLOUR_RED

/* item icons */
#define SHIELD_COLOUR 0x79de
#define HOURGLASS_COLOUR COLOUR_GOLD
#define FREEZE_COLOUR 0x67fc
#define MAP_ITEM_COLOUR 0xfb85
#define BOOTS_COLOUR 0x3433
#define LURE_COLOUR 0x1ff8
#define CHEST_COLOUR 0x1b2c

/* info box under the room */
#define HUD_LINE_COLOUR 0x55ad  /* the line along its top: light grey */
#define HUD_EMPTY_COLOUR RGB16(48, 48, 64) /* the unfilled part of a bar */

#define COIN_SHINE 0xffff /* glint on the coin */
#define STAR_DIM_COLOUR 0x1084

/* walls and torches: these take red, green, blue directly */
#define BRICK_COLOUR RGB(86, 42, 36)
#define MORTAR_COLOUR RGB(34, 24, 28)
#define WOOD_COLOUR RGB(130, 84, 44)
#define IRON_COLOUR RGB(120, 120, 130)
#define FLAME_COLOUR RGB(240, 110, 20)
#define CORE_COLOUR RGB(255, 220, 80) /* middle of the flame */

/* =========================================================================
 * Room to grow
 *
 * Not settings: the desktop god mode redefines these so it can change the
 * values above while the game runs. On the board they are the same thing.
 * ========================================================================= */
#define ENEMY_CAPACITY MAX_ENEMIES
#define MAP_CAPACITY MAP_SIZE
#define ITEM_CAPACITY ITEMS_PER_FLOOR
#define SPECIAL_ROOM_CAPACITY                                                  \
  (TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS + WEB_ROOMS)
#define CONFIG_TABLE static const /* a table built from settings */
#define LIVES_AT_START MAX_LIVES  /* for variables set before main */
#define TEMPO_AT_START TEMPO_NORMAL_PERCENT
#define ENDLESS_COUNT(n) (n)      /* enemies on an Endless floor */
#define START_SPOT(i) (i)         /* where the i-th enemy stands in a room */
#define ENEMIES_BLOCK 1           /* they can't walk through each other */
#define HEARTS_SHOWN MAX_LIVES    /* more lives than this show as a number */

/* =========================================================================
 * Limit checks
 * ========================================================================= */
_Static_assert(EASY_TIME_S >= 1 && EASY_TIME_S <= 255 && MEDIUM_TIME_S >= 1 &&
                   MEDIUM_TIME_S <= 255 && HARD_TIME_S >= 1 &&
                   HARD_TIME_S <= 255,
               "mode times must be 1 to 255 seconds");
_Static_assert(EASY_COIN_TARGET >= 1 && EASY_COIN_TARGET <= 255 &&
                   MEDIUM_COIN_TARGET >= 1 && MEDIUM_COIN_TARGET <= 255 &&
                   HARD_COIN_TARGET >= 1 && HARD_COIN_TARGET <= 255,
               "coin targets must be 1 to 255");
_Static_assert(RANDOM_COIN_PERCENT_MIN <= RANDOM_COIN_PERCENT_MAX &&
                   RANDOM_TIME_S_MIN >= 1 &&
                   RANDOM_TIME_S_MIN <= RANDOM_TIME_S_MAX &&
                   RANDOM_COIN_TARGET_MIN >= 1 &&
                   RANDOM_COIN_TARGET_MIN <= RANDOM_COIN_TARGET_MAX &&
                   RANDOM_COIN_TARGET_MAX <= 255,
               "check the Random mode ranges");

_Static_assert(EASY_ENEMY_COUNT <= MAX_ENEMIES &&
                   MEDIUM_ENEMY_COUNT <= MAX_ENEMIES &&
                   HARD_ENEMY_COUNT <= MAX_ENEMIES,
               "a difficulty has more enemies than MAX_ENEMIES");
_Static_assert(NUM_AMBUSHERS >= 0 && NUM_AMBUSHERS <= MAX_ENEMIES,
               "NUM_AMBUSHERS must be 0 to MAX_ENEMIES");
_Static_assert(
    ENDLESS_BASE_MOVE_MS > ENDLESS_RAMP_FLOORS * ENDLESS_STEP_MOVE_MS &&
        ENDLESS_BASE_WAIT_MS >= ENDLESS_RAMP_FLOORS * ENDLESS_STEP_WAIT_MS &&
        ENDLESS_BASE_HOP_MS >= ENDLESS_RAMP_FLOORS * ENDLESS_STEP_HOP_MS &&
        ENDLESS_BASE_RESPAWN_MS >=
            ENDLESS_RAMP_FLOORS * ENDLESS_STEP_RESPAWN_MS,
    "the Endless ramp goes below zero");

_Static_assert(MAP_SIZE >= 2 && MAP_SIZE <= 8, "MAP_SIZE must be 2 to 8");
_Static_assert(SPAWN_DISTANCE <= 2 * (MAP_SIZE / 2),
               "SPAWN_DISTANCE is too big for MAP_SIZE: the game would hang");
_Static_assert(128 % WIPE_STEP == 0, "WIPE_STEP must divide into 128");
_Static_assert(TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS + WEB_ROOMS <=
                   MAP_SIZE * MAP_SIZE - 4,
               "too many special rooms for MAP_SIZE: the game would hang");
_Static_assert(TREASURE_ROOMS + SHRINE_ROOMS + SPIKE_ROOMS + WEB_ROOMS > 0,
               "keep at least one special room");
_Static_assert(TREASURE_COINS >= 1 && TREASURE_COINS <= 99,
               "TREASURE_COINS must be 1 to 99");
_Static_assert(SPIKE_DOWN_MS + SPIKE_WARNING_MS + SPIKE_UP_MS < 65000,
               "the spike cycle is too long");
_Static_assert((PLAYER_MOVE_MS * (8 + SLOW_EXTRA_EIGHTHS) *
                (8 + WEB_SLOW_EIGHTHS)) / 64 <= 255,
               "slowed on a web, the player would be too slow");
_Static_assert(ENTRY_GAP >= 1, "ENTRY_GAP must be at least 1");
_Static_assert((PLAYER_MOVE_MS * (8 + SLOW_EXTRA_EIGHTHS)) / 8 <= 255 &&
                   (PLAYER_MOVE_MS * BOOTS_INTERVAL_EIGHTHS) / 8 <= 255,
               "PLAYER_MOVE_MS is too slow");
_Static_assert(ITEMS_PER_FLOOR >= 1 && HARD_ITEMS_PER_FLOOR <= ITEMS_PER_FLOOR,
               "HARD_ITEMS_PER_FLOOR can't be more than ITEMS_PER_FLOOR");
_Static_assert(MAX_LIVES >= 1 && MAX_LIVES <= 9, "MAX_LIVES must be 1 to 9");
_Static_assert(STREAK_BONUS_S <= 9, "a longer bonus message won't fit");
_Static_assert(TEMPO_LOW_1_S > TEMPO_LOW_2_S &&
                   TEMPO_LOW_2_S > TEMPO_LOW_3_S &&
                   TEMPO_LOW_3_S > TEMPO_LOW_4_S,
               "the TEMPO_LOW times must get smaller from 1 to 4");
_Static_assert(TEMPO_NORMAL_PERCENT > 0 && TEMPO_LOW_1_PERCENT > 0 &&
                   TEMPO_LOW_2_PERCENT > 0 && TEMPO_LOW_3_PERCENT > 0 &&
                   TEMPO_LOW_4_PERCENT > 0,
               "a music speed of 0 would divide by zero");
_Static_assert(KICK_MS * KICK_FALL_HZ < KICK_START_HZ,
               "the kick drum would fall below 0 Hz");

#endif // !GAME_CONFIG_H_
