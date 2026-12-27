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

static bool is_water(char c) {
  return c == '~' || c == 'u' || c == 'r' || c == 'd' || c == 'l';
}

static bool current_dir(char c, Dir *out) {
  if (c == 'u') { *out = NORTH; return true; }
  if (c == 'r') { *out = EAST;  return true; }
  if (c == 'd') { *out = SOUTH; return true; }
  if (c == 'l') { *out = WEST;  return true; }
  return false;
}

static bool medusa_kind(char k) {
  return k == 'G' || k == 'W' || k == 'Z';
}

// Visit each distinct underlying square once, including partial overlaps.
#define TILES(p) for (int y = (p).y / 2; y <= ((p).y + 1) / 2; ++y) \
                   for (int x = (p).x / 2; x <= ((p).x + 1) / 2; ++x)

static bool touches(const Game *g, Pos p, char terrain) {
  TILES(p) if (g->map[y][x] == terrain) return true;
  return false;
}

static bool touches_water(const Game *g, Pos p) {
  TILES(p) if (is_water(g->map[y][x])) return true;
  return false;
}

static bool all_water(const Game *g, Pos p) {
  TILES(p) if (!is_water(g->map[y][x])) return false;
  return true;
}

static bool tile_in_pos(Pos p, int tx, int ty) {
  return tx >= p.x / 2 && tx <= (p.x + 1) / 2 && ty >= p.y / 2 && ty <= (p.y + 1) / 2;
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
      } else if (strchr("SCHDMKGWZLY", c)) {
        if (g->nmobs == MAX_MOBS) return false;
        g->mobs[g->nmobs++] = (Mob){.pos=p, .home=p, .kind=c,
          .dir=(c == 'D' || c == 'Z') ? SOUTH : EAST, .cooldown=HZ};
        c = '.';
      } else if (!strchr(".#RT~!urdlck:+^>v<o*VEP", c)) return false;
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
    if (c == '*') {
      // Magic shots are a tool too, owned for as long as any are left.
      g->shots += 2;
      if (!g->tools) g->selected = SHOT;
      g->tools |= 1 << SHOT;
    }
    g->map[y][x] = '.';
    ++g->stars;
    for (int i = 0; i < TOOLS; ++i) if (g->grant[i] == g->stars) {
      // A room power just earned goes into the hand, even over the shot.
      if (!(g->tools & ~(1 << SHOT))) g->selected = (Tool)i;
      g->tools |= 1 << i;
    }
  }
  // Step rejects entry into an unpowered chest before any movement.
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
  // Launch an egg all the way off the bank, so the next step boards it.
  if (shell && touches_water(g, to)) {
    to = offset(*object, d, 2);
    if (!inside(to) || !all_water(g, to) || occupied(g, to, object)) return false;
  } else {
    TILES(to) {
      char c = g->map[y][x];
      if (!strchr(".P:+ck^>v<", c) || against(c, x, y, *object, d)) return false;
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
  // At the bank the player can be half on land and half on an egg.
  for (int y = p.y; y <= p.y+1; ++y) for (int x = p.x; x <= p.x+1; ++x) {
    if (!is_water(g->map[y/2][x/2])) continue;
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

static void wear_cracked(Game *g, Pos from, Pos to) {
  TILES(from) {
    if (tile_in_pos(to, x, y)) continue;
    if (g->map[y][x] == 'c') g->map[y][x] = 'k';
    else if (g->map[y][x] == 'k') g->map[y][x] = '~';
  }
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
    if (m->form == ASLEEP) return;
    if (m->form == AWAKE) {
      if (m->kind == 'K' || m->kind == 'Y') return;
      if (m->kind == 'L') { m->form = ASLEEP; return; }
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
  g->heading = g->facing;
  g->dragging = obstacle || (raft && same(*raft, to));
  if (g->dragging) g->dragged = obstacle ? *obstacle : to;
  ++g->steps; // Only voluntary half-steps, not currents or enemy pushes.
  wear_cracked(g, from, to);
  g->cooldown = g->step_len = touches(g, from, ':') ? 6 : STEP;
  if (danger) g->outcome = LOST;
  else collect(g);
}

static void first_step(Game *g) {
  step(g);
  if (g->cooldown && g->cooldown < FIRST_STEP) g->cooldown = g->step_len = FIRST_STEP;
}

void game_face(Game *g, Dir direction) { g->facing = direction; }

void game_walk(Game *g, bool pressed) {
  if (g->outcome != ACTIVE || g->walking == pressed) return;
  g->walking = pressed;
  if (pressed) {
    if (g->cooldown) g->step_pending = true;
    else first_step(g);
  } else if (g->step_len == FIRST_STEP && g->cooldown > FIRST_STEP - STEP) {
    // Let go early: that half-step finishes at the ordinary pace.
    g->cooldown -= FIRST_STEP - STEP;
    g->step_len = STEP;
  }
}

void game_cycle(Game *g) {
  if (!g->tools) return;
  do { g->selected = (Tool)((g->selected + 1) % TOOLS); }
  while (!(g->tools & (1 << g->selected)));
}

bool game_use(Game *g) {
  if (g->outcome != ACTIVE || !g->tools) return false;
  if (g->selected == SHOT) return game_fire(g); // A shot needs no alignment.
  if (!aligned(g->hero)) return false;
  Pos p = offset(g->hero, g->facing, 2);
  if (!inside(p) || occupied(g, p, NULL)) return false;
  char *c = &g->map[p.y/2][p.x/2];
  if (g->selected == BRIDGE && (is_water(*c) || *c == '!')) {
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

static bool launch_bolt(Game *g, Pos p, Dir d, bool hostile, bool sword) {
  for (int i = 0; i < MAX_BOLTS; ++i) if (!g->bolts[i].live) {
    g->bolts[i] = (Bolt){p, d, hostile, true, sword};
    return true;
  }
  return false;
}

bool game_fire(Game *g) {
  if (!g->shots || g->outcome != ACTIVE || !launch_bolt(g, g->hero, g->facing, false, false))
    return false;
  if (!--g->shots) {
    g->tools &= ~(1 << SHOT);
    if (g->selected == SHOT) game_cycle(g);
  }
  return true;
}

static bool cover(const Game *g, Pos p) {
  TILES(p) if (strchr("#R", g->map[y][x])) return true;
  for (int i = 0; i < g->nblocks; ++i) if (overlaps(p, g->blocks[i])) return true;
  for (int i = 0; i < g->nmobs; ++i) {
    const Mob *m = &g->mobs[i];
    if (m->form == GONE) continue;
    if (m->form == SHELL || m->form == ASLEEP || m->kind == 'K') {
      if (overlaps(p, m->pos)) return true;
    }
  }
  return false;
}

static bool clear_ray(const Game *g, Pos from, Pos to, Dir d) {
  for (Pos p = offset(from, d, 1); !same(p, to); p = offset(p, d, 1)) {
    if (!inside(p) || cover(g, p)) return false;
  }
  return true;
}

static void fly(Game *g, Bolt *b) {
  Pos p = offset(b->pos, b->dir, 1);
  b->live = false;
  if (!inside(p)) return;
  TILES(p) if (strchr("#R", g->map[y][x])) return;
  for (int i = 0; i < g->nblocks; ++i) if (overlaps(p, g->blocks[i])) return;
  for (int i = 0; i < g->nmobs; ++i) {
    Mob *m = &g->mobs[i];
    if (m->form == GONE || !overlaps(m->pos, p)) continue;
    if (b->hostile) {
      if (m->form == SHELL || m->form == ASLEEP || m->kind == 'K') return;
      continue;
    }
    // Medusa and sleeping Leepers absorb friendly shots without turning into eggs.
    if (medusa_kind(m->kind) || m->form == ASLEEP) return;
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

static bool can_step_mob(const Game *g, Pos from, Pos p, Dir d) {
  if (!inside(p)) return false;
  TILES(p) {
    char c = g->map[y][x];
    if (!strchr(".Po*:ck^>v<", c) || against(c, x, y, from, d)) return false;
  }
  return true;
}

static bool try_move(Game *g, Mob *m, Dir d) {
  Pos p = offset(m->pos, d, 1);
  if (!can_step_mob(g, m->pos, p, d) || occupied(g, p, &m->pos)) return false;
  m->dir = d;
  m->pos = p;
  if (overlaps(p, g->hero)) {
    if (m->kind == 'L') m->form = ASLEEP;
    else g->outcome = LOST;
  }
  return true;
}

static void shooter(Game *g, Mob *m, int x, int y, bool sword, uint16_t charge) {
  // Build a visible charge only while a clear line of sight is maintained.
  if (x && y) { m->timer = 0; return; }
  Dir d = x ? (x < 0 ? WEST : EAST) : (y < 0 ? NORTH : SOUTH);
  if (m->dir != d) m->timer = 0;
  m->dir = d;
  if (!clear_ray(g, m->pos, g->hero, d)) { m->timer = 0; return; }
  if (++m->timer >= charge) {
    launch_bolt(g, m->pos, d, true, sword);
    m->timer = 0;
    m->cooldown = sword ? 14 : 16;
  }
}

static void rocky_step(Game *g, Mob *m, int x, int y) {
  if (!(x && y)) {
    Dir d = x ? (x < 0 ? WEST : EAST) : (y < 0 ? NORTH : SOUTH);
    if (clear_ray(g, m->pos, g->hero, d)) {
      Pos p = offset(m->pos, d, 1);
      m->dir = d;
      if (can_step_mob(g, m->pos, p, d) && !occupied(g, p, &m->pos)) {
        if (overlaps(p, g->hero)) {
          // Non-lethal push/pin along the charge direction.
          Pos hp = offset(g->hero, d, 1);
          if (can_step_mob(g, g->hero, hp, d) && !occupied(g, hp, &m->pos) &&
              !overlaps(hp, p)) {
            wear_cracked(g, g->hero, hp);
            g->hero = hp;
            m->pos = p;
            collect(g);
          }
        } else {
          m->pos = p;
        }
      }
      m->cooldown = 4;
      return;
    }
  }
  if (!try_move(g, m, m->dir)) {
    m->dir = (Dir)((m->dir + 2) % 4);
    try_move(g, m, m->dir);
  }
  m->cooldown = 16;
}

static void animate_mob(Game *g, Mob *m) {
  if (m->form == ASLEEP) return;
  if (m->form != AWAKE) {
    if (--m->timer) return;
    if (m->form == GONE || touches_water(g, m->pos)) {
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
  int x = g->hero.x - m->pos.x, y = g->hero.y - m->pos.y;
  if (m->kind == 'K') {
    if (x) m->dir = x < 0 ? WEST : EAST;
    return;
  }
  if (m->cooldown && --m->cooldown) return;
  if (m->kind == 'M' && g->stars < g->total) return;
  if (m->kind == 'S') {
    shooter(g, m, x, y, false, FIRE_WARNING);
  } else if (m->kind == 'G') {
    shooter(g, m, x, y, true, 6);
  } else if (m->kind == 'W' || m->kind == 'Z') {
    if (!(x && y)) {
      Dir d = x ? (x < 0 ? WEST : EAST) : (y < 0 ? NORTH : SOUTH);
      if (clear_ray(g, m->pos, g->hero, d)) {
        m->dir = d;
        launch_bolt(g, m->pos, d, true, true);
        m->cooldown = 14;
        return;
      }
    }
    if (!try_move(g, m, m->dir)) try_move(g, m, (Dir)((m->dir + 2) % 4));
    m->cooldown = 10;
  } else if (m->kind == 'Y') {
    rocky_step(g, m, x, y);
  } else if (m->kind == 'H' || m->kind == 'D') {
    if (!try_move(g, m, m->dir)) try_move(g, m, (Dir)((m->dir + 2) % 4));
    m->cooldown = 10;
  } else {
    // Chasers: C (Alma) and L (Leeper).
    Dir h = x < 0 ? WEST : EAST, v = y < 0 ? NORTH : SOUTH;
    bool horizontal = x*x >= y*y;
    if (!try_move(g, m, horizontal ? h : v) && x && y) try_move(g, m, horizontal ? v : h);
    m->cooldown = (m->kind == 'L') ? 12 : 14;
  }
}

// Moves happen at once; stride lets the renderer glide through them afterwards.
static void step_mob(Game *g, Mob *m) {
  Pos was = m->pos;
  Form form = m->form;
  uint8_t left = m->cooldown;
  animate_mob(g, m);
  if (form == AWAKE && m->form == AWAKE && !same(was, m->pos)) m->stride = m->cooldown;
  else if (m->form != AWAKE || m->cooldown >= left) m->stride = 0;
}

static void drift_eggs(Game *g) {
  if (g->tick % 10 != 0) return;
  for (int i = 0; i < g->nmobs; ++i) {
    Mob *m = &g->mobs[i];
    if (m->form != SHELL || !all_water(g, m->pos)) continue;
    // Give the player a brief window to hop aboard right after launching an egg.
    bool rider = same(g->hero, m->pos);
    if (!rider && m->timer > 8 * HZ - 20) continue;
    Dir d = EAST;
    bool found = false;
    TILES(m->pos) if (current_dir(g->map[y][x], &d)) { found = true; break; }
    if (!found) continue;
    Pos next = offset(m->pos, d, 1);
    if (!inside(next) || !all_water(g, next) || occupied(g, next, &m->pos)) continue;
    m->pos = next;
    if (rider) {
      g->hero = next;
      collect(g);
    }
  }
}

void game_tick(Game *g) {
  if (g->outcome != ACTIVE) return;
  ++g->tick;
  if (g->cooldown) --g->cooldown;
  if (!g->cooldown && (g->walking || g->step_pending)) {
    if (g->step_pending && g->walking) first_step(g);
    else step(g);
    g->step_pending = false;
    if (g->outcome != ACTIVE) return;
  }
  drift_eggs(g);
  for (int i = 0; i < MAX_BOLTS; ++i) {
    Bolt *b = &g->bolts[i];
    bool fireball = b->hostile && !b->sword;
    if (b->live && !(fireball && g->tick % FIREBALL_TICKS)) fly(g, b);
  }
  for (int i = 0; i < g->nmobs; ++i) step_mob(g, &g->mobs[i]);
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
