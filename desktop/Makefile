# Builds the game for a computer. Needs a C compiler, make and SDL2.
CC ?= cc
SDL_CONFIG ?= sdl2-config
BUILD := build
GAME := $(BUILD)/dungeon

# every game source except the ones that drive hardware (platform.c replaces them)
HARDWARE := ../src/st7735s.c ../src/io.c ../src/highscore.c
SOURCES := platform.c $(filter-out $(HARDWARE),$(wildcard ../src/*.c ../src/scenes/*.c))
HEADERS := $(wildcard include/*.h ../include/*.h ../include/*/*.h)

# char is unsigned on the board, so make it unsigned here too
CFLAGS += -std=gnu11 -O2 -Wall -Wextra -funsigned-char
CFLAGS += -Iinclude -I../include -include compat.h $(shell $(SDL_CONFIG) --cflags | sed 's/-Dmain=SDL_main//')
# on Windows, leave out SDL's own main() and keep a console for messages
LDLIBS += $(filter-out -lSDL2main -mwindows -lmingw32 -Dmain=SDL_main,$(shell $(SDL_CONFIG) --libs))

ifeq ($(DEBUG),1)
CFLAGS += -g -DDEBUG -DLOGLEVEL=LOGLEVEL_DEBUG
endif

.PHONY: all run clean compiledb

all: $(GAME)

$(GAME): $(SOURCES) $(HEADERS) Makefile
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS) $(LDLIBS)

run: $(GAME)
	./$(GAME)

clean:
	rm -rf $(BUILD)

# For clangd. Only platform.c needs an entry: clangd uses the database nearest
# to a file, so src/ and include/ keep PlatformIO's one in the project root.
# Windows editors need Windows paths, so convert them when under MSYS2.
ifneq ($(shell command -v cygpath 2>/dev/null),)
native = $(shell cygpath -m '$(1)')
else
native = $(1)
endif
DB_FLAGS = $(foreach f,$(CFLAGS),$(if $(filter -I/%,$f),-I$(call native,$(patsubst -I%,%,$f)),$f))

compiledb:
	@printf '[{"directory": "%s", "file": "platform.c", "command": "%s"}]\n' \
		'$(call native,$(CURDIR))' '$(CC) $(DB_FLAGS) -c platform.c' > compile_commands.json
	@echo Wrote desktop/compile_commands.json
