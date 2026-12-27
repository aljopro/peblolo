#pragma once

#include "pebble.h"
#include "game.h"

// Draw the complete Peblolo game screen (playfield and compact NES HUD).
void art_game(GContext *ctx, const Game *g, int room_index, int try_number);

// Draw the 18 x 18 Lolo-style hero at its top-left corner.
void art_hero(GContext *ctx, int x, int y, Dir dir);

// Draw the ADVENTURES OF PEBLOLO banner over Peblolo and a far-off castle.
void art_title(GContext *ctx);

// Draw the beveled golden-tan border frame for menu/pause/guide screens.
void art_frame(GContext *ctx);
