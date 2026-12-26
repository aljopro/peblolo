#include "art.h"

#include <stdio.h>
#include <string.h>

enum { SCREEN_W = 200, SCREEN_H = 228, FIELD_X = 1, FIELD_Y = 1,
       TILE = 18, FIELD_PIXELS = 198, HUD_Y = 200 };

#define C(hex) GColorFromHEX(hex)
#define ink C(0x071522)
#define deep C(0x000055)
#define stone C(0x405567)
#define stone_hi C(0x718A98)
#define water C(0x0055aa)
#define water_hi C(0x55aaff)
#define gold C(0xFFD66B)
#define cream C(0xFFF3D1)
#define leaf C(0x39765C)
#define leaf_hi C(0x7AC58D)
#define sand C(0xC69C67)
#define coral C(0xF27659)
#define violet C(0x8F83D7)
#define pale C(0xD5E4E7)

static void fill(GContext *ctx, int x, int y, int w, int h, GColor color) {
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_rect(ctx, GRect(x, y, w, h), 0, GCornerNone);
}

static void line(GContext *ctx, int x1, int y1, int x2, int y2, GColor color) {
  graphics_context_set_stroke_color(ctx, color);
  graphics_draw_line(ctx, GPoint(x1, y1), GPoint(x2, y2));
}

static void dot(GContext *ctx, int x, int y, GColor color) {
  fill(ctx, x, y, 2, 2, color);
}

static void tile_base(GContext *ctx, int x, int y, char t, unsigned variation) {
  fill(ctx, x, y, TILE, TILE, deep);
  switch (t) {
    case '#':
      fill(ctx, x, y, TILE, TILE, stone);
      fill(ctx, x, y, TILE, 2, stone_hi);
      fill(ctx, x, y, 2, TILE, stone_hi);
      fill(ctx, x + 2, y + 8, 15, 1, ink);
      fill(ctx, x + 9, y + 1, 1, 7, ink);
      fill(ctx, x + 4, y + 9, 1, 8, ink);
      fill(ctx, x + 13, y + 9, 1, 8, ink);
      break;
    case 'R':
      fill(ctx, x + 2, y + 4, 14, 11, stone);
      fill(ctx, x + 4, y + 2, 10, 3, stone_hi);
      fill(ctx, x + 5, y + 5, 8, 2, pale);
      fill(ctx, x + 3, y + 14, 13, 2, ink);
      fill(ctx, x + 10, y + 9, 3, 1, deep);
      break;
    case 'T':
      fill(ctx, x + 7, y + 11, 4, 6, sand);
      for (int i = 0; i < 3; ++i) {
        int left = x + 3 + i, top = y + 10 - 4*i;
        fill(ctx, left-1, top+2, 14-2*i, 3, leaf);
        fill(ctx, left+1, top, 10-2*i, 3, C(0x00aa55));
        fill(ctx, left+2, top, 4, 2, leaf_hi);
      }
      break;
    case '~':
      fill(ctx, x, y, TILE, TILE, water);
      fill(ctx, x + 2 + (variation % 4), y + 4, 7, 1, water_hi);
      fill(ctx, x + 10 - (variation % 3), y + 9, 6, 1, water_hi);
      fill(ctx, x + 3, y + 14, 5, 1, C(0x70C7C6));
      break;
    case '!':
      fill(ctx, x, y, TILE, TILE, C(0x542B3B));
      fill(ctx, x + 2, y + 3, 14, 12, C(0xD64D42));
      fill(ctx, x + 4, y + 7, 10, 8, C(0xFF8C48));
      fill(ctx, x + 7, y + 4, 4, 4, gold);
      fill(ctx, x + 1, y + 15, 16, 2, ink);
      break;
    case ':':
      fill(ctx, x, y, TILE, TILE, C(0x9B805C));
      dot(ctx, x + 3, y + 4, C(0xE6C58A));
      dot(ctx, x + 12, y + 7, sand);
      dot(ctx, x + 7, y + 13, C(0xE6C58A));
      break;
    case '+':
      fill(ctx, x, y, TILE, TILE, C(0x244A48));
      fill(ctx, x + 8, y + 6, 2, 9, leaf_hi);
      fill(ctx, x + 5, y + 9, 3, 2, leaf);
      fill(ctx, x + 10, y + 11, 3, 2, leaf);
      fill(ctx, x + 7, y + 3, 4, 4, coral);
      dot(ctx, x + 6, y + 4, gold);
      break;
    case '=':
      fill(ctx, x, y, TILE, TILE, water);
      fill(ctx, x + 1, y + 4, 16, 10, sand);
      fill(ctx, x + 1, y + 4, 16, 2, C(0xE4C590));
      fill(ctx, x + 3, y + 8, 2, 2, stone_hi);
      fill(ctx, x + 13, y + 8, 2, 2, stone_hi);
      break;
    default:
      if ((variation & 3) == 0) dot(ctx, x + 3, y + 4, C(0x315065));
      break;
  }
}

static void pointer(GContext *ctx, int x, int y, Dir d, GColor color) {
  static const int vx[] = {0, 1, 0, -1}, vy[] = {-1, 0, 1, 0};
  for (int i = 0; i < 4; ++i) {
    int cx = x + vx[d]*(2-i), cy = y + vy[d]*(2-i);
    if (vx[d]) fill(ctx, cx, cy-i, 1, 2*i+1, color);
    else fill(ctx, cx-i, cy, 2*i+1, 1, color);
  }
}

static void draw_gate(GContext *ctx, int x, int y, char t) {
  fill(ctx, x + 2, y + 2, 14, 14, violet);
  fill(ctx, x + 3, y + 3, 12, 12, C(0x5500aa));
  Dir d = t == '^' ? NORTH : t == '>' ? EAST : t == 'v' ? SOUTH : WEST;
  pointer(ctx, x+9, y+9, d, cream);
}

static void draw_star(GContext *ctx, int x, int y, bool charged) {
  GColor c = charged ? cream : gold;
  fill(ctx, x + 8, y + 3, 2, 12, c);
  fill(ctx, x + 3, y + 8, 12, 2, c);
  fill(ctx, x + 5, y + 5, 8, 8, c);
  fill(ctx, x + 6, y + 6, 6, 6, charged ? C(0x76E1D2) : C(0xFFAA55));
  dot(ctx, x + 8, y + 8, cream);
}

static void draw_beacon(GContext *ctx, int x, int y, bool lit) {
  fill(ctx, x + 3, y + 5, 12, 11, ink);
  fill(ctx, x + 5, y + 7, 8, 8, lit ? C(0x2B8A87) : stone);
  fill(ctx, x + 4, y + 4, 10, 3, stone_hi);
  fill(ctx, x + 7, y + 2, 4, 4, lit ? gold : pale);
  if (lit) {
    fill(ctx, x + 8, y, 2, 2, cream);
    dot(ctx, x + 3, y + 3, gold);
    dot(ctx, x + 13, y + 2, gold);
  } else {
    fill(ctx, x + 8, y + 8, 2, 4, violet);
  }
}

static void draw_exit(GContext *ctx, int x, int y, bool open) {
  fill(ctx, x + 3, y + 2, 12, 14, open ? C(0x255F57) : C(0x394858));
  fill(ctx, x + 5, y + 4, 8, 12, open ? C(0x4A9B78) : stone);
  fill(ctx, x + 6, y + 5, 6, 10, open ? C(0x91D79C) : C(0x65737C));
  fill(ctx, x + 8, y + 9, 2, 2, gold);
  if (open) { dot(ctx, x + 7, y + 3, cream); dot(ctx, x + 11, y + 3, cream); }
  else { fill(ctx, x + 6, y + 6, 6, 2, ink); }
}

static void draw_block(GContext *ctx, int x, int y, bool on_relay) {
  fill(ctx, x + 2, y + 2, 14, 14, on_relay ? C(0x287C75) : C(0x986C4C));
  fill(ctx, x + 3, y + 3, 12, 12, on_relay ? C(0x56AA86) : C(0xD0A16D));
  fill(ctx, x + 4, y + 4, 10, 2, on_relay ? C(0xB3E5A0) : C(0xF0CC8A));
  line(ctx, x + 5, y + 5, x + 12, y + 12, on_relay ? C(0x215E55) : C(0x78533F));
  line(ctx, x + 12, y + 5, x + 5, y + 12, on_relay ? C(0x215E55) : C(0x78533F));
  dot(ctx, x + 3, y + 3, on_relay ? gold : cream);
  if (on_relay) {
    fill(ctx, x + 7, y + 7, 4, 4, C(0x2B9A84));
    dot(ctx, x + 8, y + 8, cream);
  }
}

static void draw_relay(GContext *ctx, int x, int y, bool active) {
  fill(ctx, x + 4, y + 5, 10, 10, ink);
  fill(ctx, x + 5, y + 6, 8, 8, active ? C(0x2B9A84) : violet);
  fill(ctx, x + 7, y + 2, 4, 4, active ? gold : pale);
  fill(ctx, x + 8, y + 8, 2, 4, cream);
  fill(ctx, x + 6, y + 9, 6, 2, cream);
}

void art_hero(GContext *ctx, int x, int y, Dir dir) {
  // A lantern beetle: shell, wing seams, six feet, glowing head and directional feelers.
  fill(ctx, x + 3, y + 7, 12, 9, ink);
  fill(ctx, x + 4, y + 6, 10, 9, C(0x2D806A));
  fill(ctx, x + 5, y + 7, 8, 6, C(0x55B77C));
  fill(ctx, x + 8, y + 7, 2, 7, C(0x24664F));
  fill(ctx, x + 5, y + 5, 8, 3, leaf_hi);
  fill(ctx, x + 6, y + 2, 6, 5, gold);
  fill(ctx, x + 7, y + 3, 4, 3, cream);
  dot(ctx, x + 8, y + 4, C(0xFFFCDB));
  line(ctx, x + 6, y + 7, x + 4, y + 4, pale);
  line(ctx, x + 11, y + 7, x + 13, y + 4, pale);
  line(ctx, x + 5, y + 11, x + 2, y + 13, ink);
  line(ctx, x + 12, y + 11, x + 15, y + 13, ink);
  line(ctx, x + 6, y + 14, x + 4, y + 17, ink);
  line(ctx, x + 11, y + 14, x + 13, y + 17, ink);
  static const int tx[] = {9, 15, 9, 2}, ty[] = {2, 9, 15, 9};
  pointer(ctx, x+tx[dir], y+ty[dir], dir, C(0xffff00));
}

static void draw_mob(GContext *ctx, const Mob *m, int x, int y, bool hunter_awake) {
  if (m->form == GONE) return;
  if (m->form == SHELL) {
    fill(ctx, x + 3, y + 8, 12, 5, ink);
    fill(ctx, x + 4, y + 5, 10, 7, C(0xD6AA70));
    fill(ctx, x + 6, y + 4, 6, 2, cream);
    fill(ctx, x + 8, y + 6, 2, 5, C(0x8C6547));
    dot(ctx, x + 14, y + 6, m->timer < 2*HZ ? coral : water_hi);
    fill(ctx, x+3, y+14, (m->timer*12 + 8*HZ-1)/(8*HZ), 2, m->timer < 2*HZ ? coral : cream);
    return;
  }
  if (m->kind == 'M') {
    fill(ctx, x + 3, y + 9, 12, 6, ink);
    fill(ctx, x + 4, y + 7, 10, 7, violet);
    fill(ctx, x + 5, y + 5, 8, 4, C(0xC7B8FF));
    fill(ctx, x + 6, y + 7, 2, hunter_awake ? 3 : 1, hunter_awake ? gold : ink);
    fill(ctx, x + 10, y + 7, 2, hunter_awake ? 3 : 1, hunter_awake ? gold : ink);
    line(ctx, x + 5, y + 14, x + 13, y + 14, pale);
    dot(ctx, x + 12, y + 4, gold);
  } else {
    GColor body = m->kind == 'S' ? coral : (m->kind == 'C' ? leaf_hi : violet);
    fill(ctx, x + 3, y + 7, 12, 8, ink);
    fill(ctx, x + 4, y + 5, 10, 9, body);
    fill(ctx, x + 6, y + 4, 6, 3, m->kind == 'S' ? C(0xFFB16E) : pale);
    fill(ctx, x + 6, y + 8, 2, 2, cream);
    fill(ctx, x + 10, y + 8, 2, 2, cream);
    fill(ctx, x + 7, y + 9, 1, 1, ink);
    fill(ctx, x + 11, y + 9, 1, 1, ink);
    if (m->kind == 'H') {
      fill(ctx, x + 6, y + 12, 6, 2, C(0xB7A8EF));
    } else if (m->kind == 'D') {
      fill(ctx, x + 7, y + 6, 2, 6, C(0xB7A8EF));
    }
    if (m->kind == 'H' || m->kind == 'D') {
      line(ctx, x + 5, y + 14, x + 3, y + 16, ink);
      line(ctx, x + 12, y + 14, x + 14, y + 16, ink);
    } else {
      line(ctx, x + 5, y + 12, x + 3, y + 14, ink);
      line(ctx, x + 12, y + 12, x + 14, y + 14, ink);
    }
  }
  if (m->kind == 'S') {
    int cx = x + 9, cy = y + 9;
    switch (m->dir) {
      case NORTH: cy = y + 2; break;
      case EAST:  cx = x + 16; break;
      case SOUTH: cy = y + 16; break;
      case WEST:  cx = x + 2; break;
    }
    fill(ctx, cx - 1, cy - 1, 3, 3, gold);
    if (m->timer) fill(ctx, x+2, y, 1+m->timer*14/HZ, 2, coral);
  }
}

static void draw_bolt(GContext *ctx, const Bolt *b, int x, int y) {
  GColor c = b->hostile ? coral : C(0x71E5D3);
  fill(ctx, x + 5, y + 7, 8, 4, ink);
  fill(ctx, x + 7, y + 5, 4, 8, ink);
  fill(ctx, x + 7, y + 6, 4, 6, c);
  fill(ctx, x + 6, y + 7, 6, 4, c);
  dot(ctx, x + 8, y + 8, cream);
  switch (b->dir) {
    case NORTH: fill(ctx, x + 7, y + 3, 4, 3, c); break;
    case EAST: fill(ctx, x + 12, y + 7, 3, 4, c); break;
    case SOUTH: fill(ctx, x + 7, y + 12, 4, 3, c); break;
    case WEST: fill(ctx, x + 3, y + 7, 3, 4, c); break;
  }
}

static void hud_text(GContext *ctx, const char *s, int x, int y, int w,
                     GColor color, GTextAlignment align) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, s, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),
                     GRect(x, y, w, 20), GTextOverflowModeTrailingEllipsis, align, NULL);
}

void art_game(GContext *ctx, const Game *g, int room_index, int lives) {
  fill(ctx, 0, 0, SCREEN_W, SCREEN_H, ink);
  for (int row = 0; row < SIDE; ++row) {
    for (int col = 0; col < SIDE; ++col) {
      int x = FIELD_X + col * TILE, y = FIELD_Y + row * TILE;
      char t = g->map[row][col];
      tile_base(ctx, x, y, t, (unsigned)(row * 7 + col * 3));
      if (t == '^' || t == 'v' || t == '<' || t == '>') draw_gate(ctx, x, y, t);
      else if (t == 'o') draw_star(ctx, x, y, false);
      else if (t == '*') draw_star(ctx, x, y, true);
      else if (t == 'V') draw_beacon(ctx, x, y, game_ready(g));
      else if (t == 'E') draw_exit(ctx, x, y, g->lit);
      else if (t == 'P') draw_relay(ctx, x, y, game_ready(g));
      else if (t == '=') fill(ctx, x+2, y+15, (g->bridge[row][col]*14+199)/200, 2, cream);
      // Fine tile seams preserve the map's grid without obscuring its art.
      line(ctx, x, y + TILE - 1, x + TILE - 1, y + TILE - 1, C(0x122B3A));
      line(ctx, x + TILE - 1, y, x + TILE - 1, y + TILE - 1, C(0x122B3A));
    }
  }
  for (unsigned i = 0; i < g->nblocks; ++i) {
    int x = FIELD_X + g->blocks[i].x * 9, y = FIELD_Y + g->blocks[i].y * 9;
    int col = g->blocks[i].x / 2, row = g->blocks[i].y / 2;
    bool on_relay = !((g->blocks[i].x | g->blocks[i].y) & 1) && g->map[row][col] == 'P';
    draw_block(ctx, x, y, on_relay);
  }
  for (unsigned i = 0; i < g->nmobs; ++i) {
    const Mob *m = &g->mobs[i];
    int x = FIELD_X + m->pos.x * 9, y = FIELD_Y + m->pos.y * 9;
    draw_mob(ctx, m, x, y, g->stars == g->total);
  }
  for (unsigned i = 0; i < MAX_BOLTS; ++i) {
    const Bolt *b = &g->bolts[i];
    if (b->live) {
      int x = FIELD_X + b->pos.x * 9;
      int y = FIELD_Y + b->pos.y * 9;
      draw_bolt(ctx, b, x, y);
    }
  }
  art_hero(ctx, FIELD_X + g->hero.x * 9, FIELD_Y + g->hero.y * 9, g->facing);

  fill(ctx, 0, HUD_Y, SCREEN_W, SCREEN_H - HUD_Y, C(0x0D2231));
  fill(ctx, 0, HUD_Y, SCREEN_W, 1, C(0x397183));
  char text[16];
  snprintf(text, sizeof text, "%02d", room_index+1);
  hud_text(ctx, text, 3, 204, 20, gold, GTextAlignmentLeft);
  fill(ctx, 25, 209, 4, 4, coral);
  fill(ctx, 31, 209, 4, 4, coral);
  fill(ctx, 26, 211, 8, 4, coral);
  fill(ctx, 29, 215, 2, 2, coral);
  snprintf(text, sizeof text, "%d", lives);
  hud_text(ctx, text, 37, 204, 15, cream, GTextAlignmentLeft);
  draw_star(ctx, 48, 205, false);
  snprintf(text, sizeof text, "%u/%u", (unsigned)g->stars, (unsigned)g->total);
  hud_text(ctx, text, 66, 204, 34, cream, GTextAlignmentLeft);
  fill(ctx, 100, 212, 10, 2, water_hi);
  fill(ctx, 104, 208, 2, 10, cream);
  snprintf(text, sizeof text, "%u", (unsigned)g->shots);
  hud_text(ctx, text, 114, 204, 18, cream, GTextAlignmentLeft);
  static const char *const tools[TOOLS] = {"BRIDGE", "HAMMER", "TURN"};
  const char *goal = g->lit ? "EXIT" : game_ready(g) ? "BEACON" :
                     g->tools ? tools[g->selected] : g->powered < g->relays ? "RELAY" : "STARS";
  fill(ctx, 136, 204, 62, 20, C(0x005555));
  hud_text(ctx, goal, 136, 204, 62, C(0x55ffff), GTextAlignmentCenter);
}
