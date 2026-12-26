#pragma once
#include <stdbool.h>
#include <stdint.h>

// Positions are top-left corners in half tiles. Actors occupy 2 x 2 units.
enum { SIDE = 11, MAX_MOBS = 12, MAX_BLOCKS = 12, MAX_BOLTS = 16, HZ = 20 };
typedef enum { NORTH, EAST, SOUTH, WEST } Dir;
typedef enum { BRIDGE, HAMMER, TURN, TOOLS } Tool;
typedef enum { ACTIVE, LOST, ESCAPED } Outcome;
typedef struct { int8_t x, y; } Pos;

// # wall, R rock, T pine, ~ river, ! lava, : sand, + flowers, ^>v< gates,
// . floor, o star, * charged star, V beacon, E exit, = temporary bridge,
// @ start (faces east), B crate, P relay (cover all with crates to light beacon),
// S sentry, C crawler, H horizontal and D vertical patrol, M sleeping hunter.
// Each nonzero grant is a one-use tool earned at that many collected stars.
typedef struct {
  const char *name, *hint;
  const char *rows[SIDE];
  uint8_t grant[TOOLS];
} Room;
extern const Room rooms[];
extern const int room_count;

typedef enum { AWAKE, SHELL, GONE } Form;
typedef struct {
  Pos pos, home;
  char kind;
  Dir dir;
  Form form;
  uint16_t timer; // Elapsed sentry charge, remaining shell life or return delay, in ticks
  uint8_t cooldown;
} Mob;
typedef struct { Pos pos; Dir dir; bool hostile, live; } Bolt;
typedef struct {
  char map[SIDE][SIDE];
  uint8_t bridge[SIDE][SIDE]; // remaining ticks
  char bridge_base; // one bridge charge per room
  Pos hero, blocks[MAX_BLOCKS];
  Dir facing;
  Mob mobs[MAX_MOBS];
  Bolt bolts[MAX_BOLTS];
  uint8_t nblocks, nmobs, stars, total, shots, relays, powered;
  uint8_t grant[TOOLS], tools; // tools is a bitmask
  Tool selected;
  bool lit, walking, step_pending;
  uint8_t cooldown;
  uint32_t tick;
  Outcome outcome;
} Game;

bool game_load(Game *g, const Room *room);
bool game_ready(const Game *g);
void game_face(Game *g, Dir direction);
void game_walk(Game *g, bool pressed);
bool game_fire(Game *g);
bool game_use(Game *g);
void game_cycle(Game *g);
void game_tick(Game *g);
