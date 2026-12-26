CC ?= cc
CFLAGS ?= -O2 -g
CORE = src/c/game.c src/c/play.c src/c/rooms.c src/c/tune.c
PEBBLE = $(if $(wildcard .host/venv/bin/pebble),.host/venv/bin/pebble,pebble)
LIBS_DIR = $(CURDIR)/.host/deps/usr/lib/x86_64-linux-gnu
ifneq ($(wildcard $(LIBS_DIR)),)
export LD_LIBRARY_PATH := $(LIBS_DIR):$(LIBS_DIR)/pulseaudio$(if $(LD_LIBRARY_PATH),:$(LD_LIBRARY_PATH))
endif

.PHONY: test build run

test: .build/game_test
	./$<

.build/game_test: tests/game_test.c tests/routes.h $(CORE) src/c/game.h src/c/play.h src/c/tune.h
	mkdir -p $(@D)
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic $(CFLAGS) -Isrc/c $(CORE) $< -o $@

build:
	$(PEBBLE) build

run: build
	$(PEBBLE) install --emulator emery
