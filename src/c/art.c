#include "art.h"
#include "sprites_data.h"

#include <stdio.h>
#include <string.h>

enum {
  SCREEN_W = 200,
  SCREEN_H = 228,
  FIELD_X = 1,
  FIELD_Y = 1,
  TILE = 18,
  HUD_Y = 200
};

// Exact Pebble Time 2 (emery) 64-color GColor8.argb values: 0xC0 | (r<<4) | (g<<2) | b
#define ARGB_BLACK    0xC0
#define ARGB_WHITE    0xFF
#define ARGB_SKY      0xDB  // #55AAFF
#define ARGB_GOLD     0xFD  // #FFFF55
#define ARGB_PEACH    0xF9  // #FFAA55
#define ARGB_BROWN    0xE4  // #AA5500
#define ARGB_CREAM    0xFE  // #FFFFAA
#define ARGB_ORANGE   0xF4  // #FF5500
#define ARGB_MAGENTA  0xF1  // #FF0055
#define ARGB_PINK     0xF6  // #FF55AA
#define ARGB_GREEN    0xD8  // #55FF55? Wait: R=01, G=11, B=01 -> 0xDD
#undef ARGB_GREEN
#define ARGB_GREEN    0xDD  // #55FF55
#define ARGB_CYAN     0xDF  // #55FFFF
#define ARGB_GRASS    0xC4  // #005500
#define ARGB_LEAF     0xC8  // #00AA00
#define ARGB_STONE    0xEF  // #AAFFFF
#define ARGB_SLATE    0xC6  // #0055AA

#define GC(argb_val) ((GColor8){.argb = (argb_val)})

static void fb_hline(GBitmap *fb, int x, int y, int w, uint8_t color) {
  if (y < 0 || y >= SCREEN_H || w <= 0) return;
  GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, (uint16_t)y);
  int x0 = x < info.min_x ? info.min_x : x;
  int x1 = x + w - 1;
  if (x1 > info.max_x) x1 = info.max_x;
  if (x0 > x1) return;
  memset(info.data + x0, color, (size_t)(x1 - x0 + 1));
}

static void fb_rect(GBitmap *fb, int x, int y, int w, int h, uint8_t color) {
  if (w <= 0 || h <= 0) return;
  int y0 = y < 0 ? 0 : y;
  int y1 = y + h;
  if (y1 > SCREEN_H) y1 = SCREEN_H;
  for (int r = y0; r < y1; ++r) {
    fb_hline(fb, x, r, w, color);
  }
}

static void fb_ellipse(GBitmap *fb, int cx, int cy, int rx, int ry, uint8_t color) {
  if (rx <= 0 || ry <= 0) return;
  int32_t rx2 = rx * rx;
  int32_t ry2 = ry * ry;
  int32_t limit = rx2 * ry2;
  for (int dy = -ry; dy <= ry; ++dy) {
    int y = cy + dy;
    if (y < 0 || y >= SCREEN_H) continue;
    int32_t dy2 = dy * dy;
    int x0 = cx - rx;
    int x1 = cx + rx;
    while (x0 <= cx && (int32_t)(x0 - cx) * (x0 - cx) * ry2 + dy2 * rx2 > limit) ++x0;
    while (x1 >= cx && (int32_t)(x1 - cx) * (x1 - cx) * ry2 + dy2 * rx2 > limit) --x1;
    if (x0 <= x1) fb_hline(fb, x0, y, x1 - x0 + 1, color);
  }
}

static void fb_blit(GBitmap *fb, int dx, int dy, const Sprite *sp) {
  int row_bytes = sp->w >> 1;
  int sy0 = dy < 0 ? -dy : 0;
  int sy1 = sp->h;
  if (dy + sy1 > SCREEN_H) sy1 = SCREEN_H - dy;
  for (int sy = sy0; sy < sy1; ++sy) {
    int y = dy + sy;
    GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, (uint16_t)y);
    const uint8_t *src = sp->px + sy * row_bytes;
    uint8_t *dst = info.data;
    int min_x = info.min_x;
    int max_x = info.max_x;
    for (int bx = 0; bx < row_bytes; ++bx) {
      uint8_t pair = src[bx];
      uint8_t i0 = (uint8_t)(pair >> 4);
      uint8_t i1 = (uint8_t)(pair & 0x0F);
      int x0 = dx + (bx << 1);
      int x1 = x0 + 1;
      if (i0 && x0 >= min_x && x0 <= max_x) dst[x0] = sp->pal[i0];
      if (i1 && x1 >= min_x && x1 <= max_x) dst[x1] = sp->pal[i1];
    }
  }
}

static void fb_blit_crop_h(GBitmap *fb, int dx, int dy, const Sprite *sp, int max_h) {
  Sprite cropped = *sp;
  if (max_h < cropped.h) cropped.h = (uint8_t)max_h;
  fb_blit(fb, dx, dy, &cropped);
}

static void fb_wall_shadow(GBitmap *fb, int x, int y, bool left, bool top) {
  if (left) {
    for (int dy = 0; dy < TILE; ++dy) {
      int py = y + dy;
      if (py < 0 || py >= SCREEN_H) continue;
      GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, (uint16_t)py);
      for (int dx = 0; dx < 4; ++dx) {
        int px = x + dx;
        if (((dx + dy) & 1) == 0 && px >= info.min_x && px <= info.max_x) {
          info.data[px] = ARGB_BLACK;
        }
      }
    }
  }
  if (top) {
    for (int dy = 0; dy < 3; ++dy) {
      int py = y + dy;
      if (py < 0 || py >= SCREEN_H) continue;
      GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, (uint16_t)py);
      for (int dx = 0; dx < TILE; ++dx) {
        int px = x + dx;
        if (((dx + dy) & 1) == 0 && px >= info.min_x && px <= info.max_x) {
          info.data[px] = ARGB_BLACK;
        }
      }
    }
  }
}

static bool is_wall(const Game *g, int row, int col) {
  return row >= 0 && row < SIDE && col >= 0 && col < SIDE && g->map[row][col] == '#';
}

static const Sprite *sword_sprite(Dir dir) {
  switch (dir) {
    case NORTH: return &SPR_SWORD_N;
    case EAST:  return &SPR_SWORD_E;
    case SOUTH: return &SPR_SWORD_S;
    case WEST:  return &SPR_SWORD_W;
  }
  return &SPR_SWORD_E;
}

static bool is_water_tile(char c) {
  return c == '~' || c == 'u' || c == 'r' || c == 'd' || c == 'l';
}

static bool is_land(const Game *g, int row, int col) {
  if (row < 0 || row >= SIDE || col < 0 || col >= SIDE) return false;
  char c = g->map[row][col];
  return !is_water_tile(c) && c != '!' && c != '#';
}

// Pose 0 stands; 1 and 2 are the two halves of the walk.
static const Sprite *hero_sprite(Dir dir, int pose) {
  static const Sprite *const frames[4][3] = {
    [NORTH] = {&SPR_HERO_N, &SPR_HERO_N_A, &SPR_HERO_N_B},
    [EAST] = {&SPR_HERO_E, &SPR_HERO_E_A, &SPR_HERO_E_B},
    [SOUTH] = {&SPR_HERO_S, &SPR_HERO_S_A, &SPR_HERO_S_B},
    [WEST] = {&SPR_HERO_W, &SPR_HERO_W_A, &SPR_HERO_W_B},
  };
  return frames[dir][pose];
}

// Draws something part way through the half-step under way, not where it will end.
// Draws something part-way through a half-step: still `behind` pixels short of
// where it now stands, having moved toward dir.
static void lag(Dir dir, int behind, int *x, int *y) {
  switch (dir) {
    case NORTH: *y += behind; break;
    case EAST:  *x -= behind; break;
    case SOUTH: *y -= behind; break;
    case WEST:  *x += behind; break;
  }
}

static void glide(const Game *g, int *x, int *y) {
  if (g->cooldown) lag(g->heading, 9 * g->cooldown / g->step_len, x, y);
}

static const Sprite *sentry_sprite(Dir dir) {
  switch (dir) {
    case NORTH: return &SPR_SENTRY_N;
    case EAST:  return &SPR_SENTRY_E;
    case SOUTH: return &SPR_SENTRY_S;
    case WEST:  return &SPR_SENTRY_W;
  }
  return &SPR_SENTRY_S;
}

static void draw_box_outline(GContext *ctx, int x, int y, int w, int h,
                             uint8_t outer, uint8_t inner) {
  graphics_context_set_stroke_color(ctx, GC(outer));
  graphics_draw_rect(ctx, GRect(x, y, w, h));
  graphics_context_set_stroke_color(ctx, GC(inner));
  graphics_draw_rect(ctx, GRect(x + 1, y + 1, w - 2, h - 2));
}

static void hud_text(GContext *ctx, const char *s, int x, int y, int w,
                     uint8_t argb, GTextAlignment align) {
  graphics_context_set_text_color(ctx, GC(argb));
  graphics_draw_text(ctx, s, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),
                     GRect(x, y, w, 18), GTextOverflowModeTrailingEllipsis, align, NULL);
}

void art_hero(GContext *ctx, int x, int y, Dir dir) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  fb_blit(fb, x, y, hero_sprite(dir, 0));
  graphics_release_frame_buffer(ctx, fb);
}

void art_frame(GContext *ctx) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  fb_rect(fb, 0, 0, SCREEN_W, SCREEN_H, ARGB_BLACK);
  for (int c = 0; c < SIDE; ++c) {
    fb_blit(fb, FIELD_X + c * TILE, FIELD_Y, &SPR_WALL_OUTER);
    fb_blit(fb, FIELD_X + c * TILE, SCREEN_H - TILE - 1, &SPR_WALL_OUTER);
  }
  for (int r = 1; r < SIDE; ++r) {
    int y = FIELD_Y + r * TILE;
    fb_blit(fb, FIELD_X, y, &SPR_WALL_OUTER_SIDE);
    fb_blit(fb, FIELD_X + (SIDE - 1) * TILE, y, &SPR_WALL_OUTER_SIDE);
  }
  fb_blit_crop_h(fb, FIELD_X, FIELD_Y + SIDE * TILE, &SPR_WALL_OUTER_SIDE, 10);
  fb_blit_crop_h(fb, FIELD_X + (SIDE - 1) * TILE, FIELD_Y + SIDE * TILE, &SPR_WALL_OUTER_SIDE, 10);
  graphics_release_frame_buffer(ctx, fb);
}

// Compact 3x5 bitmap glyphs for crisp "ADVENTURES OF" banner above the logo.
#define G3(r0, r1, r2, r3, r4) \
  ((uint16_t)(((r0) << 12) | ((r1) << 9) | ((r2) << 6) | ((r3) << 3) | (r4)))

static uint16_t glyph_3x5(char ch) {
  switch (ch) {
    case 'A': return G3(02, 05, 07, 05, 05); // .#. #.# ### #.# #.#
    case 'D': return G3(06, 05, 05, 05, 06); // ##. #.# #.# #.# ##.
    case 'E': return G3(07, 04, 06, 04, 07); // ### #.. ##. #.. ###
    case 'F': return G3(07, 04, 06, 04, 04); // ### #.. ##. #.. #..
    case 'N': return G3(07, 05, 05, 05, 05); // ### #.# #.# #.# #.#
    case 'O': return G3(07, 05, 05, 05, 07); // ### #.# #.# #.# ###
    case 'R': return G3(07, 05, 06, 05, 05); // ### #.# ##. #.# #.#
    case 'S': return G3(07, 04, 07, 01, 07); // ### #.. ### ..# ###
    case 'T': return G3(07, 02, 02, 02, 02); // ### .#. .#. .#. .#.
    case 'U': return G3(05, 05, 05, 05, 07); // #.# #.# #.# #.# ###
    case 'V': return G3(05, 05, 05, 05, 02); // #.# #.# #.# #.# .#.
    default:  return 0;
  }
}

static void fb_text_3x5(GBitmap *fb, const char *s, int x, int y, int sc,
                        uint8_t color, uint8_t shadow) {
  for (int pass = 0; pass < 2; ++pass) {
    int cx = x;
    uint8_t col = pass == 0 ? shadow : color;
    int ox = pass == 0 ? sc : 0;
    int oy = pass == 0 ? sc : 0;
    for (const char *p = s; *p; ++p) {
      uint16_t bits = glyph_3x5(*p);
      for (int r = 0; r < 5; ++r) {
        int row = (bits >> ((4 - r) * 3)) & 7;
        for (int c = 0; c < 3; ++c) {
          if (row & (1 << (2 - c))) {
            fb_rect(fb, cx + c * sc + ox, y + r * sc + oy, sc, sc, col);
          }
        }
      }
      cx += 4 * sc;
    }
  }
}

static const uint8_t logo_glyphs[7][7] = {
  {0x1E, 0x1F, 0x1B, 0x1F, 0x1E, 0x18, 0x18}, // P
  {0x1F, 0x1F, 0x18, 0x1E, 0x18, 0x1F, 0x1F}, // E
  {0x1E, 0x1B, 0x1B, 0x1E, 0x1B, 0x1B, 0x1E}, // B
  {0x18, 0x18, 0x18, 0x18, 0x18, 0x1F, 0x1F}, // L
  {0x0E, 0x1F, 0x1B, 0x1B, 0x1B, 0x1F, 0x0E}, // O
  {0x18, 0x18, 0x18, 0x18, 0x18, 0x1F, 0x1F}, // L
  {0x0E, 0x1F, 0x1B, 0x1B, 0x1B, 0x1F, 0x0E}, // O
};

// A sprite blown up to scale x scale blocks. A tint paints its whole shape one
// color, for a drop shadow.
static void fb_blit_scaled(GBitmap *fb, int dx, int dy, const Sprite *sp, int scale,
                           uint8_t tint) {
  int row_bytes = sp->w >> 1;
  for (int sy = 0; sy < sp->h; ++sy) {
    for (int sx = 0; sx < sp->w; ++sx) {
      uint8_t pair = sp->px[sy * row_bytes + (sx >> 1)];
      uint8_t i = (sx & 1) ? (uint8_t)(pair & 0x0F) : (uint8_t)(pair >> 4);
      if (i) fb_rect(fb, dx + sx * scale, dy + sy * scale, scale, scale,
                     tint ? tint : sp->pal[i]);
    }
  }
}

static void fb_grass(GBitmap *fb, int top, int bottom) {
  static const uint8_t blade[12] = {1, 3, 2, 0, 2, 4, 1, 0, 3, 2, 1, 0};
  fb_rect(fb, 0, top, SCREEN_W, bottom - top, ARGB_GRASS);
  for (int x = 0; x < SCREEN_W; ++x) {
    int h = blade[x % 12];
    fb_rect(fb, x, top - h, 1, h, ARGB_GRASS);
  }
  for (int y = top; y < bottom - 1; y += 2) {
    for (int x = (y * 5) % 9; x < SCREEN_W; x += 9) fb_rect(fb, x, y, 2, 1, ARGB_LEAF);
  }
}

// One stone tower: lit from the left, with a pointed slate roof.
static void fb_tower(GBitmap *fb, int x, int base, int w, int h) {
  fb_rect(fb, x, base - h, w, h, ARGB_STONE);
  fb_rect(fb, x + w - 3, base - h, 3, h, ARGB_SKY);
  fb_rect(fb, x, base - h, 1, h, ARGB_SLATE);
  fb_rect(fb, x + w - 1, base - h, 1, h, ARGB_SLATE);
  fb_rect(fb, x + w / 2 - 1, base - h + 4, 2, 4, ARGB_SLATE); // Window slit.
  for (int r = 0; r <= w / 2; ++r) {
    fb_hline(fb, x + w / 2 - r - 1, base - h - w / 2 + r - 1, 2 * r + 2, ARGB_SLATE);
  }
}

// A castle a long way off, 54 pixels wide, standing on the line y = base.
static void fb_castle(GBitmap *fb, int x, int base) {
  fb_tower(fb, x + 18, base, 18, 28); // Keep, behind the wall.
  fb_rect(fb, x + 26, base - 46, 1, 9, ARGB_SLATE);
  fb_rect(fb, x + 27, base - 46, 7, 4, ARGB_MAGENTA);
  fb_rect(fb, x + 8, base - 14, 38, 14, ARGB_STONE);
  for (int m = x + 9; m < x + 45; m += 6) fb_rect(fb, m, base - 17, 3, 3, ARGB_STONE);
  fb_hline(fb, x + 8, base - 14, 38, ARGB_SLATE);
  for (int row = 0; row < 2; ++row) {
    for (int m = x + 12 + row * 4; m < x + 44; m += 8) {
      fb_rect(fb, m, base - 10 + row * 5, 3, 1, ARGB_SLATE);
    }
  }
  fb_tower(fb, x, base, 11, 24);
  fb_tower(fb, x + 43, base, 11, 24);
  fb_ellipse(fb, x + 27, base - 7, 4, 4, ARGB_SLATE); // Gate arch.
  fb_rect(fb, x + 23, base - 7, 9, 7, ARGB_SLATE);
}

void art_title(GContext *ctx) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;

  // Sky down to the horizon + black lower info area
  fb_rect(fb, 0, 0, SCREEN_W, 159, ARGB_SKY);
  fb_rect(fb, 0, 159, SCREEN_W, SCREEN_H - 159, ARGB_BLACK);

  // Fluffy white NES clouds behind logo
  fb_ellipse(fb, 18, 56, 32, 20, ARGB_WHITE);
  fb_ellipse(fb, 54, 47, 30, 18, ARGB_WHITE);
  fb_ellipse(fb, 109, 46, 35, 19, ARGB_WHITE);
  fb_ellipse(fb, 161, 48, 26, 17, ARGB_WHITE);
  fb_ellipse(fb, 191, 54, 21, 17, ARGB_WHITE);
  fb_rect(fb, 0, 56, SCREEN_W, 20, ARGB_WHITE);
  fb_ellipse(fb, 14, 74, 24, 11, ARGB_WHITE);
  fb_ellipse(fb, 52, 77, 30, 11, ARGB_WHITE);
  fb_ellipse(fb, 100, 79, 32, 11, ARGB_WHITE);
  fb_ellipse(fb, 146, 77, 30, 11, ARGB_WHITE);
  fb_ellipse(fb, 188, 73, 22, 12, ARGB_WHITE);

  // Subtitle sitting cleanly inside the blue sky above the clouds
  const char *sub = "ADVENTURES OF";
  int sub_w = (int)strlen(sub) * 8 - 2;
  fb_text_3x5(fb, sub, (SCREEN_W - sub_w) / 2, 8, 2, ARGB_WHITE, ARGB_BLACK);

  // Chunky peach-gold PEBLOLO block logo with thick black outline
  const int px_s = 4;
  const int adv = 5 * px_s + 5;
  const int lx0 = 14;
  const int ly0 = 47;
  for (int pass = 0; pass < 2; ++pass) {
    for (int i = 0; i < 7; ++i) {
      int ox = lx0 + i * adv;
      for (int ry = 0; ry < 7; ++ry) {
        uint8_t row = logo_glyphs[i][ry];
        for (int rx = 0; rx < 5; ++rx) {
          if (!(row & (1 << (4 - rx)))) continue;
          int x0 = ox + rx * px_s;
          int y0 = ly0 + ry * px_s;
          if (pass == 0) {
            fb_rect(fb, x0 - 2, y0 - 2, px_s + 5, px_s + 6, ARGB_BLACK);
          } else {
            uint8_t fill = ry == 0 ? ARGB_CREAM : (ry == 6 ? ARGB_BROWN : ARGB_PEACH);
            fb_rect(fb, x0, y0, px_s, px_s, fill);
          }
        }
      }
    }
  }

  // Little clouds far away, a castle on the horizon, and Peblolo up close.
  fb_ellipse(fb, 90, 112, 11, 3, ARGB_WHITE);
  fb_ellipse(fb, 98, 109, 7, 3, ARGB_WHITE);
  fb_ellipse(fb, 188, 100, 9, 3, ARGB_WHITE);
  fb_castle(fb, 126, 147);
  fb_grass(fb, 146, 159);
  fb_blit_scaled(fb, 17, 97, &SPR_HERO_S, 3, ARGB_BLACK);
  fb_blit_scaled(fb, 20, 95, &SPR_HERO_S, 3, 0);
  fb_hline(fb, 0, 159, SCREEN_W, ARGB_PEACH);

  graphics_release_frame_buffer(ctx, fb);
}

void art_game(GContext *ctx, const Game *g, int room_index, int try_number) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (fb) {
    fb_rect(fb, 0, 0, SCREEN_W, SCREEN_H, ARGB_BLACK);

    uint32_t anim_slow = g->tick >> 3;
    uint32_t anim_step = (g->tick >> 2) & 1;

    // Terrain & tile-level objects
    for (int row = 0; row < SIDE; ++row) {
      for (int col = 0; col < SIDE; ++col) {
        int x = FIELD_X + col * TILE;
        int y = FIELD_Y + row * TILE;
        char t = g->map[row][col];
        bool border = (row == 0 || row == SIDE - 1 || col == 0 || col == SIDE - 1);

        if (t == '#') {
          if (border) {
            bool side_col = (col == 0 || col == SIDE - 1) && row > 0 && row < SIDE - 1;
            fb_blit(fb, x, y, side_col ? &SPR_WALL_OUTER_SIDE : &SPR_WALL_OUTER);
          } else {
            fb_blit(fb, x, y, &SPR_WALL_INNER);
          }
          continue;
        }

        if (t == 'E') {
          fb_blit(fb, x, y, row == 0 ? &SPR_WALL_TOP_LEDGE : &SPR_FLOOR);
          fb_blit(fb, x, y, g->lit ? &SPR_EXIT_OPEN : &SPR_EXIT_CLOSED);
          continue;
        }

        if (t == '~') {
          fb_blit(fb, x, y, ((anim_slow + (uint32_t)(row + col)) & 1) ? &SPR_WATER_1 : &SPR_WATER_0);
        } else if (t == 'u') {
          fb_blit(fb, x, y, &SPR_CURRENT_N);
        } else if (t == 'r') {
          fb_blit(fb, x, y, &SPR_CURRENT_E);
        } else if (t == 'd') {
          fb_blit(fb, x, y, &SPR_CURRENT_S);
        } else if (t == 'l') {
          fb_blit(fb, x, y, &SPR_CURRENT_W);
        } else if (t == '!') {
          fb_blit(fb, x, y, ((anim_slow + (uint32_t)(row + col)) & 1) ? &SPR_LAVA_1 : &SPR_LAVA_0);
        } else if (t == ':') {
          fb_blit(fb, x, y, &SPR_SAND);
        } else if (t == '+') {
          fb_blit(fb, x, y, &SPR_GRASS);
        } else if (t == 'c') {
          fb_blit(fb, x, y, &SPR_BRIDGE_CRACK1);
        } else if (t == 'k') {
          fb_blit(fb, x, y, &SPR_BRIDGE_CRACK2);
        } else if (t == '=') {
          bool horiz = is_land(g, row, col - 1) || is_land(g, row, col + 1);
          fb_blit(fb, x, y, horiz ? &SPR_BRIDGE_H : &SPR_BRIDGE_V);
          uint8_t left = g->bridge[row][col];
          int bw = (left * 14 + 199) / 200;
          fb_rect(fb, x + 2, y + 15, bw, 2, left < 60 ? ARGB_ORANGE : ARGB_GOLD);
        } else {
          fb_blit(fb, x, y, &SPR_FLOOR);
        }

        if (!is_water_tile(t) && t != '!') {
          bool sh_left = is_wall(g, row, col - 1);
          bool sh_top = is_wall(g, row - 1, col);
          if (sh_left || sh_top) fb_wall_shadow(fb, x, y, sh_left, sh_top);
        }

        switch (t) {
          case 'R': fb_blit(fb, x, y, &SPR_BOULDER); break;
          case 'T': fb_blit(fb, x, y, &SPR_BUSH); break;
          case 'o': fb_blit(fb, x, y, &SPR_HEART); break;
          case '*': fb_blit(fb, x, y, &SPR_HEART_CHARGED); break;
          case 'V':
            fb_blit(fb, x, y, (game_ready(g) || g->lit) ? &SPR_CHEST_OPEN : &SPR_CHEST_CLOSED);
            break;
          case 'P':
            fb_blit(fb, x, y, game_ready(g) ? &SPR_RELAY_ON : &SPR_RELAY_OFF);
            break;
          case '^': fb_blit(fb, x, y, &SPR_GATE_N); break;
          case '>': fb_blit(fb, x, y, &SPR_GATE_E); break;
          case 'v': fb_blit(fb, x, y, &SPR_GATE_S); break;
          case '<': fb_blit(fb, x, y, &SPR_GATE_W); break;
          default: break;
        }
      }
    }

    // Emerald push-blocks
    for (unsigned i = 0; i < g->nblocks; ++i) {
      int x = FIELD_X + g->blocks[i].x * 9;
      int y = FIELD_Y + g->blocks[i].y * 9;
      int col = g->blocks[i].x / 2;
      int row = g->blocks[i].y / 2;
      bool on_relay = !((g->blocks[i].x | g->blocks[i].y) & 1) && g->map[row][col] == 'P';
      if (g->dragging && g->blocks[i].x == g->dragged.x && g->blocks[i].y == g->dragged.y)
        glide(g, &x, &y);
      fb_blit(fb, x, y, on_relay ? &SPR_BLOCK_LIT : &SPR_BLOCK);
    }

    // Enemies and eggs
    bool awake = g->stars == g->total;
    for (unsigned i = 0; i < g->nmobs; ++i) {
      const Mob *m = &g->mobs[i];
      if (m->form == GONE) continue;
      int x = FIELD_X + m->pos.x * 9;
      int y = FIELD_Y + m->pos.y * 9;
      if (g->dragging && m->form == SHELL && m->pos.x == g->dragged.x && m->pos.y == g->dragged.y)
        glide(g, &x, &y);
      if (m->form == AWAKE && m->stride) lag(m->dir, 9 * m->cooldown / m->stride, &x, &y);
      if (m->form == ASLEEP) {
        fb_blit(fb, x, y, &SPR_LEEPER_SLEEP);
      } else if (m->form == SHELL) {
        bool cracking = m->timer < 2 * HZ;
        fb_blit(fb, x, y, cracking ? &SPR_EGG_CRACK : &SPR_EGG);
        int tw = (m->timer * 14 + 8 * HZ - 1) / (8 * HZ);
        fb_rect(fb, x + 2, y + 16, tw, 2, cracking ? ARGB_MAGENTA : ARGB_GOLD);
      } else {
        const Sprite *sp = &SPR_CRAWLER_0;
        switch (m->kind) {
          case 'S': sp = sentry_sprite(m->dir); break;
          case 'C': sp = anim_step ? &SPR_CRAWLER_1 : &SPR_CRAWLER_0; break;
          case 'H': sp = anim_step ? &SPR_HPATROL_1 : &SPR_HPATROL_0; break;
          case 'D': sp = anim_step ? &SPR_VPATROL_1 : &SPR_VPATROL_0; break;
          case 'M': sp = awake ? &SPR_HUNTER_AWAKE : &SPR_HUNTER_SLEEP; break;
          case 'K': sp = m->dir == WEST ? &SPR_SNAKEY_L : &SPR_SNAKEY_R; break;
          case 'G': sp = m->timer ? &SPR_MEDUSA_1 : &SPR_MEDUSA_0; break;
          case 'W': case 'Z': sp = anim_step ? &SPR_DONMEDUSA_1 : &SPR_DONMEDUSA_0; break;
          case 'L': sp = anim_step ? &SPR_LEEPER_1 : &SPR_LEEPER_0; break;
          case 'Y': sp = anim_step ? &SPR_ROCKY_1 : &SPR_ROCKY_0; break;
          default: break;
        }
        fb_blit(fb, x, y, sp);
        if ((m->kind == 'S' || m->kind == 'G') && m->timer) {
          int max_t = m->kind == 'G' ? 6 : FIRE_WARNING;
          int cw = 1 + (m->timer * 14) / max_t;
          fb_rect(fb, x + 2, y, cw, 2, m->kind == 'G' ? ARGB_CYAN : ARGB_ORANGE);
        }
      }
    }

    // Magic bolts, fireballs & flying Medusa swords
    for (unsigned i = 0; i < MAX_BOLTS; ++i) {
      const Bolt *b = &g->bolts[i];
      if (!b->live) continue;
      int x = FIELD_X + b->pos.x * 9;
      int y = FIELD_Y + b->pos.y * 9;
      // On the tick a fireball moves, draw it halfway there so it glides.
      if (b->hostile && !b->sword && !(g->tick % FIREBALL_TICKS)) {
        x -= b->dir == EAST ? 4 : b->dir == WEST ? -4 : 0;
        y -= b->dir == SOUTH ? 4 : b->dir == NORTH ? -4 : 0;
      }
      if (b->sword) fb_blit(fb, x, y, sword_sprite(b->dir));
      else fb_blit(fb, x, y, b->hostile ? &SPR_BOLT_HOSTILE : &SPR_BOLT_HERO);
    }

    // Hero: a step pose for most of each half-step, alternating sides.
    int hx = FIELD_X + g->hero.x * 9, hy = FIELD_Y + g->hero.y * 9;
    glide(g, &hx, &hy);
    int pose = g->cooldown > 1 ? 1 + (int)(g->steps & 1) : 0;
    // Seen from the front or back, he rocks toward the foot he's standing on.
    if (pose && (g->facing == NORTH || g->facing == SOUTH)) hx += pose == 1 ? -1 : 1;
    fb_blit(fb, hx, hy, hero_sprite(g->facing, pose));

    // Bottom HUD chrome + pixel icons
    fb_rect(fb, 0, HUD_Y, SCREEN_W, SCREEN_H - HUD_Y, ARGB_BLACK);
    fb_hline(fb, 0, HUD_Y, SCREEN_W, ARGB_PEACH);
    fb_blit(fb, 26, 208, &SPR_ICON_HERO);
    fb_blit(fb, 54, 208, &SPR_ICON_HEART);
    fb_blit(fb, 96, 208, &SPR_ICON_SHOT);

    if (g->tools && !g->lit && !game_ready(g)) {
      const Sprite *ti = g->selected == SHOT ? &SPR_ICON_SHOT :
                         g->selected == BRIDGE ? &SPR_ICON_BRIDGE :
                         g->selected == HAMMER ? &SPR_ICON_HAMMER : &SPR_ICON_TURN;
      fb_blit(fb, 138, 208, ti);
    }

    graphics_release_frame_buffer(ctx, fb);
  }

  // Crisp system HUD text & PW frame drawn after releasing FB
  char text[16];
  snprintf(text, sizeof text, "%02d", room_index + 1);
  hud_text(ctx, text, 3, 205, 22, ARGB_GOLD, GTextAlignmentLeft);

  snprintf(text, sizeof text, "%d", try_number);
  hud_text(ctx, text, 40, 205, 17, ARGB_WHITE, GTextAlignmentLeft);

  snprintf(text, sizeof text, "%u/%u", (unsigned)g->stars, (unsigned)g->total);
  hud_text(ctx, text, 68, 205, 28, ARGB_WHITE, GTextAlignmentLeft);

  snprintf(text, sizeof text, "%u", (unsigned)g->shots);
  hud_text(ctx, text, 110, 205, 20, ARGB_WHITE, GTextAlignmentLeft);

  draw_box_outline(ctx, 134, 203, 63, 22, ARGB_WHITE, ARGB_MAGENTA);

  if (g->lit) {
    hud_text(ctx, "EXIT", 136, 205, 59, ARGB_GREEN, GTextAlignmentCenter);
  } else if (game_ready(g)) {
    hud_text(ctx, "CHEST", 136, 205, 59, ARGB_GOLD, GTextAlignmentCenter);
  } else if (g->tools) {
    static const char *const short_names[TOOLS] = {"BRDG", "HMR", "ARW", "SHOT"};
    hud_text(ctx, short_names[g->selected], 151, 205, 43, ARGB_WHITE, GTextAlignmentCenter);
  } else if (g->powered < g->relays) {
    hud_text(ctx, "RELAY", 136, 205, 59, ARGB_CYAN, GTextAlignmentCenter);
  } else {
    hud_text(ctx, "HEART", 136, 205, 59, ARGB_PINK, GTextAlignmentCenter);
  }
}
