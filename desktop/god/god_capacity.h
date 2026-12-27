/* included at the end of god_config.h: room for values to be raised */
#undef ENEMY_CAPACITY
#define ENEMY_CAPACITY 200
#undef MAP_CAPACITY
#define MAP_CAPACITY 16
#undef ITEM_CAPACITY
#define ITEM_CAPACITY 200
#undef SPECIAL_ROOM_CAPACITY
#define SPECIAL_ROOM_CAPACITY 256
#undef CONFIG_TABLE
#define CONFIG_TABLE static /* writable, so the menu can change it */

int god_endless_count(int normal);
#undef ENDLESS_COUNT
#define ENDLESS_COUNT(n) god_endless_count(n)

#undef LIVES_AT_START
#define LIVES_AT_START GODDEF_MAX_LIVES
#undef TEMPO_AT_START
#define TEMPO_AT_START GODDEF_TEMPO_NORMAL_PERCENT

/* there are 9 places to stand, so past 9 enemies share and overlap */
#undef START_SPOT
#define START_SPOT(i) ((i) % 9)
#undef ENEMIES_BLOCK
#define ENEMIES_BLOCK (MAX_ENEMIES <= 9) /* or they would jam each other */
#undef HEARTS_SHOWN
#define HEARTS_SHOWN 9

/* messages quote a setting by name, filled in when they are shown */
#undef CONFIG_TEXT
#define CONFIG_TEXT(x) "{" #x "}"
