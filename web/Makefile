# Builds the game for a web page with Emscripten: make, then make serve.
# It is the desktop version (../desktop) compiled to WebAssembly.
EMCC ?= emcc
PYTHON ?= python3
PORT ?= 8000
BUILD := build
SITE := $(BUILD)/site

HARDWARE := ../src/st7735s.c ../src/io.c ../src/highscore.c
WRAPPED := $(addprefix ../src/,enemy.c items.c rooms.c room_types.c infobox.c \
	status.c help_screen.c scenes.c scenes/game_scene.c scenes/menu_scene.c)
SOURCES := ../desktop/platform.c $(wildcard ../desktop/god/*.c) \
	$(filter-out $(HARDWARE) $(WRAPPED),$(wildcard ../src/*.c ../src/scenes/*.c))
HEADERS := $(wildcard ../desktop/include/*.h ../desktop/god/*.h \
	../desktop/god/*.inc ../include/*.h ../include/*/*.h)
GENERATED := $(BUILD)/god_config.h

CFLAGS := -std=gnu11 -O2 -Wall -funsigned-char -Wno-sign-compare -DGOD_MODE
CFLAGS += -I../desktop/include -I../include -I../src -I../desktop/god \
	-I$(BUILD) -include compat.h -include god_config.h
CFLAGS += -sUSE_SDL=2

# ASYNCIFY lets the game keep its own main loop and delays
LDFLAGS := -sUSE_SDL=2 -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 \
	-sFORCE_FILESYSTEM=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web \
	--shell-file shell.html -sMINIFY_HTML=0

# the same settings file the desktop version reads, if there is one
ifneq ($(wildcard ../desktop/overrides.cfg),)
LDFLAGS += --embed-file ../desktop/overrides.cfg@/overrides.cfg
HEADERS += ../desktop/overrides.cfg
endif

.PHONY: all serve clean compiledb

all: $(SITE)/index.html

$(GENERATED): ../include/game_config.h ../include/notes.h ../include/colours.h \
		../desktop/god/gen.awk
	@mkdir -p $(BUILD)
	awk -v out=$(BUILD) -f ../desktop/god/gen.awk $(filter %.h,$^)

$(SITE)/index.html: $(SOURCES) $(WRAPPED) $(HEADERS) $(GENERATED) shell.html Makefile
	@mkdir -p $(SITE)
	$(EMCC) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS)

serve: all
	$(PYTHON) -m http.server $(PORT) -d $(SITE)

clean:
	rm -rf $(BUILD)

# For clangd, with the web-only code (#ifdef __EMSCRIPTEN__) switched on. It
# replaces the desktop version's database; "make -C desktop compiledb" puts that
# back. Builds first, as that is when SDL's headers get fetched.
ifneq ($(shell command -v cygpath 2>/dev/null),)
native = $(shell cygpath -m '$(1)')
else
native = $(1)
endif
compiledb: all
	@sysroot="$$(em-config CACHE)/sysroot"; \
	printf '[{"directory": "%s", "file": "%s", "command": "%s"}]\n' \
		'$(call native,$(CURDIR))' \
		'$(call native,$(abspath ../desktop/platform.c))' \
		"clang --target=wasm32-unknown-emscripten --sysroot=$$sysroot -D__EMSCRIPTEN__ -isystem $$sysroot/include/SDL2 $(filter-out -sUSE_SDL=2,$(CFLAGS)) -c ../desktop/platform.c" \
		> ../desktop/compile_commands.json
	@echo Wrote desktop/compile_commands.json for the web version