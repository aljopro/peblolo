#pragma once
#include <stdbool.h>
#include <stdint.h>

// Positions are top-left corners in half tiles. Actors occupy 2 x 2 units.
enum { SIDE = 11, MAX_MOBS = 12, MAX_BLOCKS = 12, MAX_BOLTS = 16, HZ = 20 };
// How long a fire-breather must keep you in sight before it fires.
enum { FIRE_WARNING = 3 * HZ };
// A fireball moves half a tile every FIREBALL_TICKS. Walking takes three, so
// it gains on a walker slowly. Magic shots and swords move every tick.
enum { FIREBALL_TICKS = 2 };
// A half-step takes STEP ticks. While a button stays down, the one it starts
// with stretches to FIRST_STEP, so a quick press moves only that far and a held
// one flows straight on into the next.
enum { STEP = 3, FIRST_STEP = HZ / 4 };
typedef enum { NORTH, EAST, SOUTH, WEST } Dir;
typedef enum { BRIDGE, HAMMER, TURN, SHOT, TOOLS } Tool;
typedef enum { ACTIVE, LOST, ESCAPED } Outcome;
typedef struct { int8_t x, y; } Pos;

// # wall, R rock, T pine, ~ river, u/r/d/l river currents (N/E/S/W),
// ! lava, : sand, + flowers/grass, ^>v< arrows, . floor,
// o heart, * magic heart, V chest, E exit stairs,
// = temporary bridge, c cracked bridge (2 uses), k badly cracked bridge (1 use),
// @ start (faces east), B emerald block, P relay pad,
// S Gol sentry, C Alma roller, H horizontal patrol, D vertical patrol,
// M sleeping Skull, K Snakey (stationary harmless target/puzzle piece),
// G stationary Medusa (immune, fires swords), W/Z Don Medusa (H/V patrol, fires swords),
// L Leeper (falls permanently ASLEEP on contact), Y Rocky (charges & pins/pushes).
// Each nonzero grant is a one-use power earned at that many collected hearts.
typedef struct {
  const char *name, *hint;
  const char *rows[SIDE];
  uint8_t grant[TOOLS];
} Room;
extern const Room rooms[];
extern const int room_count;

typedef enum { AWAKE, SHELL, GONE, ASLEEP } Form;
typedef struct {
  Pos pos, home;
  char kind;
  Dir dir;
  Form form;
  uint16_t timer; // Elapsed charge, remaining egg life or return delay, in ticks
  uint8_t cooldown;
  uint8_t stride; // Ticks the step in progress lasts, for drawing it; 0 at rest.
} Mob;
typedef struct { Pos pos; Dir dir; bool hostile, live, sword; } Bolt;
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
  // The half-step under way, so it can be drawn as a glide: its length in ticks,
  // its direction, and where the block or egg moving with the hero now is.
  uint8_t step_len;
  Dir heading;
  Pos dragged;
  bool dragging;
  uint32_t tick, steps;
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
