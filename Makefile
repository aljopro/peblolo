CC ?= cc
CFLAGS ?= -O2 -g
CORE = src/c/game.c src/c/play.c src/c/rooms.c src/c/tune.c
PEBBLE = $(if $(wildcard .host/venv/bin/pebble),.host/venv/bin/pebble,pebble)
LIBS_DIR = $(CURDIR)/.host/deps/usr/lib/x86_64-linux-gnu
ifneq ($(wildcard $(LIBS_DIR)),)
export LD_LIBRARY_PATH := $(LIBS_DIR):$(LIBS_DIR)/pulseaudio$(if $(LD_LIBRARY_PATH),:$(LD_LIBRARY_PATH))
endif

WARNINGS = -std=c11 -Wall -Wextra -Werror -pedantic

.PHONY: help test sanitize sprites sprites-check check build run clean

help:
	@echo "make test     run the tests on this computer"
	@echo "make check    everything CI checks before building"
	@echo "make sprites  regenerate the sprites from art/"
	@echo "make build    build build/peblolo.pbw"
	@echo "make run      build and start it in the emulator"
	@echo "make clean    remove build output"

test: .build/game_test
	./$<

.build/game_test: tests/game_test.c tests/routes.h $(CORE) src/c/game.h src/c/play.h src/c/tune.h
	mkdir -p $(@D)
	$(CC) $(WARNINGS) $(CFLAGS) -Isrc/c $(CORE) $< -o $@

# The same tests, stopping on any bad memory access or undefined behaviour.
sanitize: .build/game_test_san
	./$<

.build/game_test_san: tests/game_test.c tests/routes.h $(CORE) src/c/game.h src/c/play.h src/c/tune.h
	mkdir -p $(@D)
	$(CC) $(WARNINGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c $(CORE) $< -o $@

sprites:
	python3 tools/gen_sprites_c.py

# Fails if art/ changed without its generated header being committed.
sprites-check: sprites
	git diff --exit-code -- src/c/sprites_data.h

check: test sanitize sprites-check

build:
	$(PEBBLE) build

run: build
	$(PEBBLE) install --emulator emery

clean:
	rm -rf .build build
