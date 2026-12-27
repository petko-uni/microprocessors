/*
 * overrides.cfg: settings for the desktop game, read at startup, so that
 * include/game_config.h stays as the board has it. Included by menu.c.
 */

#define OVERRIDES_FILE "overrides.cfg" /* in the desktop folder */

static int s_start[GOD_COUNT]; /* what this run began with */
static int s_start_tables[4][ITEM_TABLE_SIZE];

static const char *const s_table_names[] = {
    "EASY_ITEM_TABLE", "MEDIUM_ITEM_TABLE", "HARD_ITEM_TABLE", "CHEST_TABLE"};

static int s_find_setting(const char *name) {
  for (int i = 0; i < GOD_COUNT; i++)
    if (!strcmp(s_settings[i].name, name))
      return i;

  return -1;
}

static char *s_trim(char *text) {
  while (isspace((unsigned char)*text))
    text++;

  char *end = text + strlen(text);
  while (end > text && isspace((unsigned char)end[-1]))
    *--end = '\0';

  return text;
}

/* a number, RGB(r, g, b), a note, a colour or another setting's name */
static bool s_parse_value(const char *text, int *out) {
  char *end;
  long number = strtol(text, &end, 0);
  int r, g, b, used = 0;

  if (end != text && (!*end || !strcmp(end, "u"))) {
    *out = number < INT_MIN ? INT_MIN : number > INT_MAX ? INT_MAX : number;
    return true;
  }

  if ((sscanf(text, "RGB ( %i , %i , %i )%n", &r, &g, &b, &used) == 3 ||
       sscanf(text, "RGB16 ( %i , %i , %i )%n", &r, &g, &b, &used) == 3) &&
      used && !text[used]) {
    r &= 255, g &= 255, b &= 255;
    *out = (uint16_t)(RGB16(r, g, b));
    return true;
  }

  for (int i = 0; i < ARRAY_LEN(s_constants); i++)
    if (!strcmp(s_constants[i].name, text)) {
      *out = s_constants[i].value;
      return true;
    }

  int id = s_find_setting(text);
  if (id >= 0)
    *out = god_value[id];

  return id >= 0;
}

/* ITEM_TABLE_SIZE item names, with or without ITEM_ in front */
static bool s_parse_table(int table, char *text) {
  static const char *const names[] = {"SHIELD", "HOURGLASS", "FREEZE", "MAP",
                                      "BOOTS",  "LURE",      "CHEST"};
  int items[ITEM_TABLE_SIZE], count = 0;

  for (char *word = strtok(text, ", \t"); word; word = strtok(NULL, ", \t")) {
    int item = -1;

    if (table == 3 && !strcmp(word, "CHEST_SLOW"))
      item = ITEM_CHEST;
    else if (table == 3 && !strcmp(word, "CHEST_PENALTY"))
      item = ITEM_NONE;
    else {
      if (!strncmp(word, "ITEM_", 5))
        word += 5;
      /* the chest can't hold another chest */
      for (int i = 0; i < (table == 3 ? ITEM_CHEST : ITEM_NONE); i++)
        if (!strcmp(word, names[i]))
          item = i;
    }

    if (item < 0 || count >= ITEM_TABLE_SIZE)
      return false;
    items[count++] = item;
  }

  if (count != ITEM_TABLE_SIZE)
    return false;

  for (int i = 0; i < ITEM_TABLE_SIZE; i++)
    god_table_set(table, i, items[i]);

  return true;
}

/* returns false if the line makes no sense */
static bool s_parse_line(char *line, int *wanted, bool *given) {
  char *text = s_trim(line);

  if (!strncmp(text, "#define", 7)) /* pasted from game_config.h */
    text = s_trim(text + 7);
  else if (*text == '#')
    return true;

  for (char *c = text; *c; c++) /* cut off a comment */
    if (*c == '#' || (c[0] == '/' && (c[1] == '/' || c[1] == '*'))) {
      *c = '\0';
      break;
    }

  if (!*s_trim(text))
    return true;

  size_t length = strcspn(text, "= \t");
  char *value = text + length;
  if (*value)
    *value++ = '\0';
  value = s_trim(value);
  if (*value == '=')
    value = s_trim(value + 1);

  for (int table = 0; table < ARRAY_LEN(s_table_names); table++)
    if (!strcmp(text, s_table_names[table]))
      return s_parse_table(table, value);

  int id = s_find_setting(text), number;
  if (id < 0 || !s_parse_value(value, &number))
    return false;

  god_value[id] = wanted[id] = number;
  given[id] = true;
  return true;
}

static void s_read_overrides(const char *path, bool must_exist) {
  static int wanted[GOD_COUNT];
  static bool given[GOD_COUNT];
  FILE *file = fopen(path, "r");

  if (!file) {
    if (must_exist)
      fprintf(stderr, "Can't open %s\n", path);
    return;
  }

  char line[512], whole[1024] = "";
  int number = 0;

  while (fgets(line, sizeof(line), file)) {
    number++;
    line[strcspn(line, "\r\n")] = '\0';
    size_t length = strlen(line);
    bool more = length && line[length - 1] == '\\';
    if (more)
      line[length - 1] = ' ';

    strncat(whole, line, sizeof(whole) - strlen(whole) - 1);
    if (more)
      continue;

    char original[sizeof(whole)];
    strcpy(original, whole);
    if (!s_parse_line(whole, wanted, given))
      fprintf(stderr, "%s:%d: ignored: %s\n", path, number, original);
    whole[0] = '\0';
  }

  fclose(file);
  printf("Loaded settings from %s\n", path);

  /* as in game_config.h, these follow another setting unless given */
  if (given[GOD_MAX_ENEMIES]) {
    if (!given[GOD_HARD_ENEMY_COUNT])
      HARD_ENEMY_COUNT = MAX_ENEMIES;
    if (!given[GOD_MEDIUM_ENEMY_COUNT])
      MEDIUM_ENEMY_COUNT = MAX_ENEMIES / 2;
  }
  if (given[GOD_AMBUSH_LEAD] && !given[GOD_AMBUSH_CLOSE])
    AMBUSH_CLOSE = 2 * AMBUSH_LEAD;

  s_sanitise();
  for (int i = 0; i < GOD_COUNT; i++)
    if (given[i] && god_value[i] != wanted[i])
      fprintf(stderr, "%s: %s = %d is out of range, using %d\n", path,
              s_settings[i].name, wanted[i], god_value[i]);
  fflush(stdout);
}

/* what "reset" goes back to */
static void s_remember_start(void) {
  memcpy(s_start, god_value, sizeof(s_start));
  for (int table = 0; table < 4; table++)
    for (int slot = 0; slot < ITEM_TABLE_SIZE; slot++)
      s_start_tables[table][slot] = god_table_get(table, slot);
}

#ifdef __EMSCRIPTEN__
/*
 * Changes made in god mode are kept in the browser, written the same way as
 * overrides.cfg, so the same code reads them back.
 */
#define SAVED_FILE "/saved.cfg"

static bool s_saved = false;

bool god_settings_saved(void) { return s_saved; }

static const char *s_item_word(int table, int item) {
  static const char *const names[] = {"SHIELD", "HOURGLASS", "FREEZE", "MAP",
                                      "BOOTS",  "LURE",      "CHEST"};

  if (table == 3 && item == ITEM_CHEST)
    return "CHEST_SLOW";
  if (item == ITEM_NONE)
    return "CHEST_PENALTY";
  return names[item];
}

void god_save_settings(void) {
  FILE *file = fopen(SAVED_FILE, "w");
  if (!file)
    return;

  for (int i = 0; i < GOD_COUNT; i++)
    if (god_value[i] != s_start[i])
      fprintf(file, "%s = %d\n", s_settings[i].name, god_value[i]);

  for (int table = 0; table < 4; table++)
    for (int slot = 0; slot < ITEM_TABLE_SIZE; slot++)
      if (god_table_get(table, slot) != s_start_tables[table][slot]) {
        fprintf(file, "%s =", s_table_names[table]);
        for (int i = 0; i < ITEM_TABLE_SIZE; i++)
          fprintf(file, " %s", s_item_word(table, god_table_get(table, i)));
        fprintf(file, "\n");
        break;
      }

  s_saved = ftell(file) > 0;
  fclose(file);

  EM_ASM({
    try {
      const text = FS.readFile('/saved.cfg', {encoding : 'utf8'});
      if (text)
        localStorage.setItem('dungeonCrawler.settings', text);
      else
        localStorage.removeItem('dungeonCrawler.settings');
    } catch (e) { /* storage blocked: the changes last until reload */
    }
  });
}

static void s_load_saved_settings(void) {
  s_saved = EM_ASM_INT({
    try {
      const text = localStorage.getItem('dungeonCrawler.settings');
      if (text)
        FS.writeFile('/saved.cfg', text);
      return text ? 1 : 0;
    } catch (e) {
      return 0;
    }
  });

  if (s_saved) {
    s_read_overrides(SAVED_FILE, false);
    god_apply();
  }
}
#endif

void god_load_overrides(void) {
#ifdef __EMSCRIPTEN__
  /* desktop/overrides.cfg is built into the page, if there was one */
  s_read_overrides("/overrides.cfg", false);
  god_apply();
  s_remember_start();
  s_load_saved_settings(); /* after, so "reset" still undoes these */
#else
  const char *chosen = getenv("DUNGEON_CONFIG");

  if (chosen)
    s_read_overrides(chosen, true);
  else { /* the program is in desktop/build, the file one level up */
    char path[1024];
    char *folder = SDL_GetBasePath();
    snprintf(path, sizeof(path), "%s../" OVERRIDES_FILE, folder ? folder : "");
    SDL_free(folder);
    s_read_overrides(path, false);
  }

  god_apply();
  s_remember_start();
#endif
}
