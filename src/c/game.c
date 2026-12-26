#include "game.h"
#include <string.h>

static const int8_t dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
static const char arrows[] = "^>v<";

static Pos offset(Pos p, Dir d, int distance) {
  return (Pos){p.x + dx[d] * distance, p.y + dy[d] * distance};
}

static bool same(Pos a, Pos b) { return a.x == b.x && a.y == b.y; }
static bool overlaps(Pos a, Pos b) {
  return a.x < b.x + 2 && a.x + 2 > b.x && a.y < b.y + 2 && a.y + 2 > b.y;
}
static bool aligned(Pos p) { return !((p.x | p.y) & 1); }
static bool inside(Pos p) {
  return p.x >= 0 && p.y >= 0 && p.x <= SIDE * 2 - 2 && p.y <= SIDE * 2 - 2;
}

// Visit each distinct underlying square once, including partial overlaps.
#define TILES(p) for (int y = (p).y / 2; y <= ((p).y + 1) / 2; ++y) \
                   for (int x = (p).x / 2; x <= ((p).x + 1) / 2; ++x)

static bool touches(const Game *g, Pos p, char terrain) {
  TILES(p) if (g->map[y][x] == terrain) return true;
  return false;
}

static bool all_water(const Game *g, Pos p) {
  TILES(p) if (g->map[y][x] != '~') return false;
  return true;
}

bool game_load(Game *g, const Room *room) {
  memset(g, 0, sizeof(*g));
  g->facing = EAST;
  int starts = 0, beacons = 0, exits = 0;
  for (int y = 0; y < SIDE; ++y) {
    const char *row = room->rows[y];
    if (!row || strlen(row) != SIDE) return false;
    for (int x = 0; x < SIDE; ++x) {
      Pos p = {2*x, 2*y};
      char c = row[x];
      if (c == '@') {
        g->hero = p;
        ++starts;
        c = '.';
      } else if (c == 'B') {
        if (g->nblocks == MAX_BLOCKS) return false;
        g->blocks[g->nblocks++] = p;
        c = '.';
      } else if (strchr("SCHDM", c)) {
        if (g->nmobs == MAX_MOBS) return false;
        g->mobs[g->nmobs++] = (Mob){.pos=p, .home=p, .kind=c,
          .dir=c == 'D' ? SOUTH : EAST, .cooldown=HZ};
        c = '.';
      } else if (!strchr(".#RT~!:+^>v<o*VEP", c)) return false;
      if (c == 'o' || c == '*') ++g->total;
      if (c == 'V') ++beacons;
      if (c == 'E') ++exits;
      if (c == 'P') ++g->relays;
      g->map[y][x] = c;
    }
  }
  for (int i = 0; i < TOOLS; ++i) {
    if (room->grant[i] > g->total) return false;
    g->grant[i] = room->grant[i];
  }
  return starts == 1 && beacons == 1 && exits == 1 && g->total && g->relays <= g->nblocks;
}

bool game_ready(const Game *g) {
  return g->stars == g->total && g->powered == g->relays;
}

static void collect(Game *g) {
  TILES(g->hero) {
    char c = g->map[y][x];
    if (c != 'o' && c != '*') continue;
    if (c == '*') g->shots += 2;
    g->map[y][x] = '.';
    ++g->stars;
    for (int i = 0; i < TOOLS; ++i) if (g->grant[i] == g->stars) {
      if (!g->tools) g->selected = (Tool)i;
      g->tools |= 1 << i;
    }
  }
  // Step rejects entry into an unpowered beacon before any movement.
  TILES(g->hero) if (g->map[y][x] == 'V') {
    g->map[y][x] = '.';
    g->lit = true;
    g->nmobs = 0;
    memset(g->bolts, 0, sizeof(g->bolts));
  }
  if (g->lit && touches(g, g->hero, 'E')) g->outcome = ESCAPED;
}

static bool occupied(const Game *g, Pos p, const Pos *ignore) {
  for (int i = 0; i < g->nblocks; ++i)
    if (&g->blocks[i] != ignore && overlaps(g->blocks[i], p)) return true;
  for (int i = 0; i < g->nmobs; ++i) {
    const Mob *m = &g->mobs[i];
    if (&m->pos != ignore && m->form != GONE && overlaps(m->pos, p)) return true;
  }
  return false;
}

// An arrow restricts entry, never departure from a partially occupied tile.
static bool against(char c, int x, int y, Pos from, Dir dir) {
  return c == arrows[(dir + 2) % 4] && !overlaps(from, (Pos){2*x, 2*y});
}

static bool push(Game *g, Pos *object, bool shell) {
  Dir d = g->facing;
  Pos to = offset(*object, d, 1);
  if (!inside(to)) return false;
  // Launch a shell all the way off the bank, so the next step boards it.
  if (shell && touches(g, to, '~')) {
    to = offset(*object, d, 2);
    if (!inside(to) || !all_water(g, to) || occupied(g, to, object)) return false;
  } else {
    TILES(to) {
      char c = g->map[y][x];
      if (!strchr(".P:+^>v<", c) || against(c, x, y, *object, d)) return false;
    }
    if (occupied(g, to, object)) return false;
  }
  if (!shell) {
    if (aligned(*object) && touches(g, *object, 'P')) --g->powered;
    if (aligned(to) && touches(g, to, 'P')) ++g->powered;
  }
  *object = to;
  return true;
}

static bool water_supported(const Game *g, Pos p) {
  // At the bank the player can be half on land and half on a shell.
  for (int y = p.y; y <= p.y+1; ++y) for (int x = p.x; x <= p.x+1; ++x) {
    if (g->map[y/2][x/2] != '~') continue;
    bool afloat = false;
    for (int k = 0; k < g->nmobs; ++k) {
      const Mob *m = &g->mobs[k];
      if (m->form == SHELL && x >= m->pos.x && x <= m->pos.x+1 &&
          y >= m->pos.y && y <= m->pos.y+1) {
        afloat = true;
        break;
      }
    }
    if (!afloat) return false;
  }
  return true;
}

static void step(Game *g) {
  Pos from = g->hero, to = offset(from, g->facing, 1);
  if (!inside(to)) return;
  TILES(to) {
    char c = g->map[y][x];
    if (strchr("#RT!", c) || against(c, x, y, from, g->facing) ||
        (c == 'V' && !game_ready(g)) || (c == 'E' && !g->lit)) return;
  }
  Pos *obstacle = NULL, *raft = NULL;
  bool shell = false, danger = false;
  for (int i = 0; i < g->nblocks; ++i) if (overlaps(to, g->blocks[i])) {
    if (obstacle) return;
    obstacle = &g->blocks[i];
  }
  for (int i = 0; i < g->nmobs; ++i) {
    Mob *m = &g->mobs[i];
    if (m->form == GONE || !overlaps(to, m->pos)) continue;
    if (m->form == AWAKE) {
      if (m->kind == 'M' && g->stars < g->total) return;
      danger = true;
    } else if (all_water(g, m->pos)) {
      if (same(from, m->pos)) raft = &m->pos;
    } else {
      if (obstacle) return;
      obstacle = &m->pos;
      shell = true;
    }
  }
  if (raft && all_water(g, to)) {
    if (occupied(g, to, raft)) return;
    *raft = to;
  } else if (!water_supported(g, to)) return;
  if (obstacle && !push(g, obstacle, shell)) return;
  g->hero = to;
  g->cooldown = touches(g, from, ':') ? 6 : 3;
  if (danger) g->outcome = LOST;
  else collect(g);
}

void game_face(Game *g, Dir direction) { g->facing = direction; }

void game_walk(Game *g, bool pressed) {
  if (g->outcome != ACTIVE || g->walking == pressed) return;
  g->walking = pressed;
  if (pressed) {
    if (g->cooldown) g->step_pending = true;
    else step(g);
  }
}

void game_cycle(Game *g) {
  if (!g->tools) return;
  do { g->selected = (Tool)((g->selected + 1) % TOOLS); }
  while (!(g->tools & (1 << g->selected)));
}

bool game_use(Game *g) {
  if (g->outcome != ACTIVE || !g->tools || !aligned(g->hero)) return false;
  Pos p = offset(g->hero, g->facing, 2);
  if (!inside(p) || occupied(g, p, NULL)) return false;
  char *c = &g->map[p.y/2][p.x/2];
  if (g->selected == BRIDGE && (*c == '~' || *c == '!')) {
    g->bridge_base = *c;
    *c = '=';
    g->bridge[p.y/2][p.x/2] = 10*HZ;
  } else if (g->selected == HAMMER && *c == 'R') {
    *c = '.';
  } else if (g->selected == TURN && strchr(arrows, *c)) {
    *c = arrows[(strchr(arrows, *c) - arrows + 1) % 4];
  } else return false;
  g->tools &= ~(1 << g->selected);
  game_cycle(g);
  return true;
}

static bool launch(Game *g, Pos p, Dir d, bool hostile) {
  for (int i = 0; i < MAX_BOLTS; ++i) if (!g->bolts[i].live) {
    g->bolts[i] = (Bolt){p, d, hostile, true};
    return true;
  }
  return false;
}

bool game_fire(Game *g) {
  if (!g->shots || g->outcome != ACTIVE || !launch(g, g->hero, g->facing, false)) return false;
  --g->shots;
  return true;
}

static bool cover(const Game *g, Pos p) {
  TILES(p) if (strchr("#R", g->map[y][x])) return true;
  for (int i = 0; i < g->nblocks; ++i) if (overlaps(p, g->blocks[i])) return true;
  return false;
}

static void fly(Game *g, Bolt *b) {
  Pos p = offset(b->pos, b->dir, 1);
  b->live = false;
  if (!inside(p) || cover(g, p)) return;
  for (int i = 0; i < g->nmobs; ++i) {
    Mob *m = &g->mobs[i];
    if (m->form == GONE || !overlaps(m->pos, p)) continue;
    if (b->hostile) {
      if (m->form == SHELL) return;
      continue;
    }
    // A passenger shoots over its own raft, not into it.
    if (m->form == SHELL && overlaps(g->hero, m->pos) && all_water(g, m->pos)) continue;
    if (m->form == SHELL) { m->form = GONE; m->timer = 4 * HZ; }
    else { m->form = SHELL; m->timer = 8 * HZ; }
    return;
  }
  if (b->hostile && overlaps(g->hero, p)) {
    g->outcome = LOST;
    return;
  }
  b->pos = p;
  b->live = true;
}

static bool try_move(Game *g, Mob *m, Dir d) {
  Pos p = offset(m->pos, d, 1);
  if (!inside(p) || occupied(g, p, &m->pos)) return false;
  TILES(p) {
    char c = g->map[y][x];
    if (!strchr(".Po*:^>v<", c) || against(c, x, y, m->pos, d)) return false;
  }
  m->dir = d;
  m->pos = p;
  if (overlaps(p, g->hero)) g->outcome = LOST;
  return true;
}

static void sentry(Game *g, Mob *m, int x, int y) {
  // Build a visible charge only while a clear line of sight is maintained.
  if (x && y) { m->timer = 0; return; }
  Dir d = x ? (x < 0 ? WEST : EAST) : (y < 0 ? NORTH : SOUTH);
  if (m->dir != d) m->timer = 0;
  m->dir = d;
  for (Pos p = m->pos; !same(p, g->hero); p = offset(p, d, 1)) {
    if (cover(g, p)) { m->timer = 0; return; }
  }
  if (++m->timer >= HZ) {
    launch(g, m->pos, d, true);
    m->timer = 0;
    m->cooldown = 16;
  }
}

static void animate_mob(Game *g, Mob *m) {
  if (m->form != AWAKE) {
    if (--m->timer) return;
    if (m->form == GONE || touches(g, m->pos, '~')) {
      m->form = GONE;
      if (occupied(g, m->home, &m->pos) || overlaps(g->hero, m->home)) {
        m->timer = HZ;
        return;
      }
      m->pos = m->home;
    }
    m->form = AWAKE;
    m->cooldown = HZ;
    return;
  }
  if (m->cooldown && --m->cooldown) return;
  if (m->kind == 'M' && g->stars < g->total) return;
  int x = g->hero.x - m->pos.x, y = g->hero.y - m->pos.y;
  if (m->kind == 'S') {
    sentry(g, m, x, y);
  } else if (m->kind == 'H' || m->kind == 'D') {
    if (!try_move(g, m, m->dir)) try_move(g, m, (Dir)((m->dir + 2) % 4));
    m->cooldown = 10;
  } else {
    Dir h = x < 0 ? WEST : EAST, v = y < 0 ? NORTH : SOUTH;
    bool horizontal = x*x >= y*y;
    if (!try_move(g, m, horizontal ? h : v) && x && y) try_move(g, m, horizontal ? v : h);
    m->cooldown = 14;
  }
}

void game_tick(Game *g) {
  if (g->outcome != ACTIVE) return;
  ++g->tick;
  if (g->cooldown) --g->cooldown;
  if (!g->cooldown && (g->walking || g->step_pending)) {
    g->step_pending = false;
    step(g);
    if (g->outcome != ACTIVE) return;
  }
  for (int i = 0; i < MAX_BOLTS; ++i) if (g->bolts[i].live) fly(g, &g->bolts[i]);
  for (int i = 0; i < g->nmobs; ++i) animate_mob(g, &g->mobs[i]);
  if (g->bridge_base) {
    for (int y = 0; y < SIDE; ++y) for (int x = 0; x < SIDE; ++x) {
      if (g->bridge[y][x] && !--g->bridge[y][x]) {
        g->map[y][x] = g->bridge_base;
        g->bridge_base = 0;
      }
    }
  }
  if (touches(g, g->hero, '!') || !water_supported(g, g->hero)) g->outcome = LOST;
}
