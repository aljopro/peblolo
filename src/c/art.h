#pragma once

#include "pebble.h"
#include "game.h"

// Draw the complete Peblolo game screen (playfield and compact status bar).
void art_game(GContext *ctx, const Game *g, int room_index, int lives);

// Draw the 18 x 18 lantern beetle at its top-left corner.
void art_hero(GContext *ctx, int x, int y, Dir dir);
