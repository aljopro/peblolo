#pragma once

#include "pebble.h"
#include "game.h"

// Draw the complete Peblolo game screen (playfield and compact NES HUD).
void art_game(GContext *ctx, const Game *g, int room_index, int lives);

// Draw the 18 x 18 Lolo-style hero at its top-left corner.
void art_hero(GContext *ctx, int x, int y, Dir dir);

// Draw the sky-and-clouds ADVENTURES OF PEBLOLO banner + water/brick diorama.
void art_title(GContext *ctx);

// Draw the beveled golden-tan border frame for menu/pause/guide screens.
void art_frame(GContext *ctx);
