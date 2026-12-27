TGT ?= release

.PHONY: upload build desktop play web web-serve web-compiledb web-clean

# the web version (needs Emscripten), see web/README.md
web:
	$(MAKE) -C web

web-serve: # then open http://localhost:8000
	$(MAKE) -C web serve

web-compiledb:
	$(MAKE) -C web compiledb

web-clean:
	$(MAKE) -C web clean

# the computer version (needs SDL2), see README.md
desktop:
	$(MAKE) -C desktop

play:
	$(MAKE) -C desktop run

clean:
	platformio -f -c vim run -v --target clean 

build:
	platformio -f -c vim run -v -e $(TGT) -a "-DHI"

upload:
	platformio -f -c vim run -v --target upload -e $(TGT)

init:
	platformio -f -c vim run -v --target compiledb -e $(TGT)
	-$(MAKE) -C desktop compiledb   # skipped with an error if SDL2 is missing