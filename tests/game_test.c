#include "play.h"
#include "routes.h"
#include "tune.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Room field = {
  .name = "Test inlet",
  .rows = {
    "###########", "#.......oE#", "#........V#", "#.........#", "#.........#",
    "#.@.......#", "#.........#", "#.........#", "#.........#", "#.........#", "###########"
  }
};

static Game inlet(const char *lane) {
  Room r = field;
  r.rows[5] = lane;
  Game g;
  assert(game_load(&g, &r));
  return g;
}

static void ticks(Game *g, int n) { while (n--) game_tick(g); }
static void tap(Game *g) { game_walk(g, true); game_walk(g, false); }
static void stride(Game *g, Dir d) {
  game_face(g, d);
  for (int j=0; j<2 && g->outcome==ACTIVE; ++j) {
    tap(g);
    ticks(g, g->cooldown);
  }
}

static void input(void) {
  Play p;
  play_begin(&p, 0);
  play_select(&p, true);
  play_select(&p, false);
  p.game = inlet("#.@*......#");
  play_down(&p, 21, 190);
  play_drag(&p, 65, 189, true);
  assert(p.game.hero.x == 4 && p.game.facing == EAST);
  play_select(&p, true);
  assert(p.game.hero.x == 5 && p.game.shots == 2);
  play_down(&p, 70, 140);
  play_drag(&p, 68, 91, false);
  play_drag(&p, 74, 140, true);
  for (int i=0; i<8; ++i) play_tick(&p);
  assert(p.game.hero.x == 5 && p.game.hero.y == 8 && p.game.shots == 2);
  assert(p.game.selected == SHOT);
  play_vertical(&p, true, false);
  assert(p.game.shots == 1 && p.game.bolts[0].dir == NORTH);
  play_select(&p, false);
  for (int i=0; i<6; ++i) play_tick(&p);
  assert(p.game.hero.y == 8);
  play_select(&p, true);
  play_back(&p);
  unsigned when = p.game.tick;
  play_tick(&p);
  assert(p.game.tick == when && p.screen == PAUSED);
  play_back(&p);
  for (int i=0; i<8; ++i) play_tick(&p);
  assert(p.game.hero.y == 7 && !p.game.walking);
  play_down(&p, 70, 10);
  play_drag(&p, 70, 45, true);
  assert(p.game.facing == SOUTH);
  play_down(&p, 70, 10);
  play_drag(&p, 20, 14, true);
  assert(p.game.facing == WEST);
}

static void touch_walk(void) {
  Play p = {.screen = PLAYING};
  p.game = inlet("#.@.......#");
  // A tap is one half-step and never shoots.
  p.game.shots = 2;
  p.game.tools = 1 << SHOT;
  p.game.selected = SHOT;
  play_down(&p, 100, 100);
  play_drag(&p, 101, 101, true);
  for (int i=0; i<20; ++i) play_tick(&p);
  assert(p.game.hero.x == 5 && p.game.shots == 2);
  // A resting finger walks until it lifts, even if it wanders.
  play_down(&p, 100, 100);
  for (int i=0; i<20; ++i) play_tick(&p);
  assert(p.game.walking && p.game.hero.x >= 9);
  play_drag(&p, 40, 100, false);
  assert(p.game.walking && p.game.facing == EAST);
  play_drag(&p, 40, 100, true);
  int x = p.game.hero.x;
  for (int i=0; i<20; ++i) play_tick(&p);
  assert(!p.game.walking && p.game.hero.x == x);
  // A slow swipe turns without stepping.
  play_down(&p, 100, 100);
  play_drag(&p, 100, 88, false);
  for (int i=0; i<10; ++i) play_tick(&p);
  play_drag(&p, 100, 70, true);
  assert(p.game.facing == NORTH && p.game.hero.x == x && p.game.hero.y == 10);
  // The last shot takes the tool away and hands over to the next one.
  p.game.tools |= 1 << HAMMER;
  play_vertical(&p, true, false);
  play_vertical(&p, true, false);
  assert(!p.game.shots && p.game.tools == (1 << HAMMER) && p.game.selected == HAMMER);
}

static void buttons(void) {
  Play p = {.screen = PLAYING};
  p.game = inlet("#.@R......#");
  p.game.tools = (1 << HAMMER) | (1 << BRIDGE);
  p.game.selected = HAMMER;
  play_vertical(&p, true, true);
  assert(p.game.selected == BRIDGE && p.game.map[5][3] == 'R');
  play_vertical(&p, true, true);
  play_vertical(&p, true, false);
  assert(p.game.map[5][3] == '.' && p.game.tools == (1 << BRIDGE));
  // Each press of Down turns right straight away, however quickly they come.
  game_face(&p.game, NORTH);
  play_turn(&p, true);
  play_turn(&p, false);
  assert(p.game.facing == EAST);
  play_turn(&p, true);
  play_turn(&p, false);
  assert(p.game.facing == SOUTH);
  // Held, it keeps turning, pausing on each direction until let go.
  play_turn(&p, true);
  assert(p.game.facing == WEST);
  for (int i=0; i<HZ*3/5-1; ++i) play_tick(&p);
  assert(p.game.facing == WEST);
  play_tick(&p);
  assert(p.game.facing == NORTH);
  for (int i=0; i<HZ*3/5; ++i) play_tick(&p);
  assert(p.game.facing == EAST);
  play_turn(&p, false);
  for (int i=0; i<HZ*2; ++i) play_tick(&p);
  assert(p.game.facing == EAST);
  // Pausing ends a spin even if the release never arrives.
  play_turn(&p, true);
  play_back(&p);
  play_back(&p);
  for (int i=0; i<HZ*2; ++i) play_tick(&p);
  assert(p.game.facing == SOUTH && p.game.hero.x == 4 && p.game.hero.y == 10);
}

static void terrain(void) {
  Game g = inlet("#.@<......#");
  stride(&g, EAST);
  assert(g.hero.x == 4);
  stride(&g, NORTH); stride(&g, EAST); stride(&g, SOUTH);
  assert(g.hero.x == 6 && g.hero.y == 10);
  stride(&g, WEST);
  assert(g.hero.x == 4);
  g = inlet("#.@:......#");
  game_walk(&g, true);
  ticks(&g, 10);
  assert(g.hero.x == 6);
  game_tick(&g);
  assert(g.hero.x == 7);
  // A quick press is one half-step; holding on keeps walking without a pause.
  g = inlet("#.@.......#");
  game_walk(&g, true);
  ticks(&g, FIRST_STEP - 1);
  game_walk(&g, false);
  ticks(&g, 20);
  assert(g.hero.x == 5);
  game_walk(&g, true);
  ticks(&g, FIRST_STEP);
  assert(g.hero.x == 7);
  ticks(&g, 3);
  assert(g.hero.x == 8);
  g = inlet("#.@BP..R..#");
  stride(&g, EAST);
  assert(g.powered == 1 && !game_ready(&g));
  stride(&g, EAST);
  assert(g.powered == 0);
  stride(&g, EAST); stride(&g, EAST);
  assert(g.blocks[0].x == 12 && g.hero.x == 10);
  g = inlet("#.@.+C....#");
  ticks(&g, 140);
  assert(g.mobs[0].pos.x == 10 && g.outcome == ACTIVE);
  g = inlet("#.@..H....#");
  ticks(&g, 20);
  assert(g.mobs[0].pos.x == 11);
  g = inlet("#.@..C....#");
  ticks(&g, 100);
  assert(g.outcome == LOST);
}

static void combat(void) {
  // A walking enemy records how long its step lasts, so it can be drawn gliding.
  Game g = inlet("#.@.#H..#.#");
  ticks(&g, HZ);
  assert(g.mobs[0].stride && g.mobs[0].stride == g.mobs[0].cooldown);
  ticks(&g, 1);
  assert(g.mobs[0].stride == g.mobs[0].cooldown + 1);
  g = inlet("#.@.#H#...#"); // Walled in: it never steps, so it never glides.
  ticks(&g, 3 * HZ);
  assert(!g.mobs[0].stride);

  g = inlet("#.@T...S..#");
  stride(&g, EAST);
  assert(g.hero.x == 4);
  ticks(&g, FIRE_WARNING - 10);
  assert(g.outcome == ACTIVE && g.mobs[0].timer && !g.bolts[0].live);
  ticks(&g, FIRE_WARNING);
  assert(g.outcome == LOST);
  g = inlet("#.@R...S..#");
  ticks(&g, HZ + 2*FIRE_WARNING);
  assert(g.outcome == ACTIVE && g.hero.x == 4);
  g = inlet("#.@.B..S..#");
  ticks(&g, HZ + 2*FIRE_WARNING);
  assert(g.outcome == ACTIVE);
  g = inlet("#.@...S...#");
  ticks(&g, HZ + FIRE_WARNING); // A mob first waits a second.
  assert(g.bolts[0].live);
  // A fireball covers half a tile every FIREBALL_TICKS, a little ahead of walking.
  int from = g.bolts[0].pos.x;
  ticks(&g, 2 * FIREBALL_TICKS);
  assert(from - g.bolts[0].pos.x == 2);
  g.nblocks = 1;
  g.blocks[0] = (Pos){8,10};
  ticks(&g, 15);
  assert(g.outcome == ACTIVE && !g.bolts[0].live);
  g = inlet("#.@*S.....#");
  stride(&g, EAST);
  assert(game_fire(&g));
  ticks(&g, 3);
  assert(g.mobs[0].form == SHELL);
  stride(&g, EAST);
  assert(g.mobs[0].pos.x == 10);
  assert(game_fire(&g));
  ticks(&g, 3);
  assert(g.mobs[0].form == GONE && !game_fire(&g));
  ticks(&g, 90);
  assert(g.mobs[0].form == GONE);
  stride(&g, WEST);
  ticks(&g, 20);
  assert(g.mobs[0].form == AWAKE && g.mobs[0].pos.x == 8);
  g = inlet("#.@*S~~...#");
  stride(&g, EAST);
  assert(game_fire(&g));
  ticks(&g, 3);
  stride(&g, EAST); stride(&g, EAST); stride(&g, EAST);
  assert(g.hero.x == 12 && g.mobs[0].pos.x == 12);
  ticks(&g, 160);
  assert(g.outcome == LOST && g.mobs[0].form == AWAKE);
  g = inlet("#.@*S.....#");
  stride(&g, EAST); assert(game_fire(&g)); ticks(&g, 161);
  assert(g.mobs[0].form == AWAKE);
}

static void tools(void) {
  for (int lava=0; lava<2; ++lava) {
    Game g = inlet(lava ? "#.@o!.....#" : "#.@o~.....#");
    g.grant[BRIDGE] = 1;
    stride(&g, EAST);
    game_face(&g, WEST);
    assert(!game_use(&g) && g.tools);
    game_face(&g, EAST);
    assert(game_use(&g) && !game_use(&g));
    stride(&g, EAST);
    ticks(&g, 193);
    assert(g.hero.x == 8 && g.outcome == ACTIVE);
    game_tick(&g);
    assert(g.outcome == LOST && g.map[5][4] == (lava ? '!' : '~'));
  }
  Game g = inlet("#.@oR<....#");
  g.grant[HAMMER] = g.grant[TURN] = 1;
  stride(&g, EAST);
  assert(game_use(&g) && g.map[5][4] == '.');
  stride(&g, EAST);
  assert(game_use(&g) && g.map[5][5] == '^' && !g.tools);
}

static void progress(void) {
  Room room = field;
  room.rows[1] = room.rows[2] = "#.........#";
  room.rows[5] = "#.@VoE..M.#";
  Game g;
  assert(game_load(&g, &room));
  stride(&g, EAST);
  assert(!g.lit && g.hero.x == 4);
  stride(&g, NORTH); stride(&g, EAST); stride(&g, EAST); stride(&g, SOUTH);
  assert(game_ready(&g) && !g.lit);
  stride(&g, EAST);
  assert(g.hero.x == 8);
  stride(&g, WEST);
  assert(g.lit && g.nmobs == 0);
  stride(&g, EAST); stride(&g, EAST);
  assert(g.outcome == ESCAPED);
  Play p;
  play_begin(&p, 0);
  play_select(&p, true);
  // Every death or restart is another try, with no limit that ends the game.
  for (int i=2; i<=5; ++i) {
    play_back(&p);
    for (int j=0; j<3; ++j) play_vertical(&p, false, false);
    play_select(&p, true);
    assert(p.screen == PLAYING && play_try(&p) == (unsigned)i && p.room == 0);
  }
  p.game = inlet("#.@..C....#");
  for (int i=0; i<120; ++i) play_tick(&p);
  assert(p.screen == RETRY && play_try(&p) == 6);
  play_select(&p, true);
  assert(p.game.outcome == ACTIVE && !p.game.stars && play_try(&p) == 6);
  // Clearing the room records the tries it took and starts the count over.
  Room exit_lane = field;
  exit_lane.rows[1] = exit_lane.rows[2] = "#.........#";
  exit_lane.rows[5] = "#.@oVE....#";
  assert(game_load(&p.game, &exit_lane));
  stride(&p.game, EAST); stride(&p.game, EAST); stride(&p.game, EAST);
  play_tick(&p);
  assert(p.screen == ARRIVAL && p.took == 6 && !p.deaths[0]);
  RoomRecord r = {0};
  play_record(&p, &r);
  assert(r.last_tries == 6 && r.fewest_tries == 6);
  p.took = 2;
  play_record(&p, &r);
  p.took = 9;
  play_record(&p, &r);
  assert(r.last_tries == 9 && r.fewest_tries == 2);
  // The count stops where it would no longer fit the status bar.
  play_begin(&p, 0);
  assert(room_count <= ROOM_SLOTS);
  p.deaths[0] = MAX_TRIES - 1;
  play_select(&p, true);
  p.game.outcome = LOST;
  play_tick(&p);
  assert(p.screen == RETRY && play_try(&p) == MAX_TRIES);
  room.rows[5] = "#.@oVB.PE.#";
  assert(game_load(&g, &room));
  stride(&g, EAST); stride(&g, EAST);
  assert(g.stars == g.total && !g.lit && g.hero.x == 6);
  room.rows[5] = "#.@oV.E...#";
  assert(game_load(&g, &room));
  stride(&g, EAST);
  assert(game_fire(&g) == false);
  g.bolts[0] = (Bolt){.pos={14,10}, .dir=WEST, .hostile=true, .live=true};
  tap(&g);
  assert(g.lit && !g.bolts[0].live);
  room.rows[5] = "#.@VoEE...#";
  assert(!game_load(&g, &room));
  room.rows[5] = "short";
  assert(!game_load(&g, &room));
}

static void route_failure(int index, const Game *g, const char *at) {
  fprintf(stderr, "%s at %td [%s] pos=%d,%d stars=%d/%d pads=%d/%d lit=%d state=%d tick=%u\n",
          rooms[index].name, at-routes[index], at, g->hero.x, g->hero.y,
          g->stars, g->total, g->powered, g->relays, g->lit, g->outcome, g->tick);
  exit(1);
}

static void records(void) {
  Play p;
  // Legacy saves only have an unlock index and a campaign-complete bit.
  play_begin(&p, 0x50420301);
  assert(play_cleared(&p, 0) && !play_cleared(&p, 1));
  play_begin(&p, 0x5042070b);
  assert(p.room == 12 && play_cleared(&p, 11) && !play_cleared(&p, 12));

  Room lane = field;
  lane.rows[1] = lane.rows[2] = "#.........#";
  lane.rows[5] = "#.@oVE....#";
  RoomRecord r = {0};
  play_begin(&p, 0);
  play_select(&p, true);
  assert(game_load(&p.game, &lane));
  play_clock_transition(&p, 1000);
  stride(&p.game, WEST);
  stride(&p.game, WEST); // wall
  stride(&p.game, EAST);
  assert(p.game.steps == 4);
  play_back(&p);
  play_clock_transition(&p, 4500);
  assert(p.elapsed_ms == 3500);
  play_back(&p);
  play_clock_transition(&p, 64500);
  play_select(&p, true);
  while (p.screen == PLAYING && p.game.tick < 100) play_tick(&p);
  assert(p.screen == ARRIVAL && p.game.steps == 9);
  play_clock_transition(&p, 67000);
  play_record(&p, &r);
  assert(r.last_ms == 6000 && r.last_steps == 9);

  play_back(&p);
  play_vertical(&p, true, false);
  play_select(&p, true);
  assert(!p.elapsed_ms && !p.game.steps);
  assert(game_load(&p.game, &lane));
  play_clock_transition(&p, 70000);
  for (int i=0; i<3; ++i) stride(&p.game, EAST);
  play_tick(&p);
  play_clock_transition(&p, 78000);
  play_record(&p, &r);
  assert(r.last_ms == 8000 && r.last_steps == 5);
  assert(r.fastest_ms == 6000 && r.fewest_steps == 5);
}

static void campaign(void) {
  assert((int)(sizeof routes/sizeof routes[0]) == room_count);
  Play p;
  play_begin(&p, 0);
  for (int i=0; i<room_count; ++i) {
    Game *g = &p.game;
    assert(p.room == i && game_load(g, &rooms[i]));
    play_select(&p, true);
    play_select(&p, false);
    const char *s = routes[i];
    for (; *s && g->outcome == ACTIVE; ++s) {
      const char *dirs = "URDLurdl";
      const char *d = strchr(dirs, *s);
      if (d) {
        Dir dir = (Dir)((d-dirs) % 4);
        if (d-dirs < 4) {
          Pos from = g->hero;
          stride(g, dir);
          if (g->outcome == ACTIVE && abs(from.x-g->hero.x) + abs(from.y-g->hero.y) != 2)
            route_failure(i, g, s);
        } else game_face(g, dir);
      } else if (*s == '.') game_tick(g);
      else if (*s == 'X') game_cycle(g);
      else if (*s == 'A') { if (!game_use(g)) route_failure(i,g,s); }
      else if (*s == 'F') { if (!game_fire(g)) route_failure(i,g,s); }
      else route_failure(i, g, s);
    }
    if (*s || g->outcome != ESCAPED || !g->lit) route_failure(i, g, s);
    play_tick(&p);
    Play saved;
    play_begin(&saved, play_checkpoint(&p));
    assert(saved.unlocked == p.room && saved.room == p.room && p.took == 1);
    assert(saved.completed == (i+1 == room_count));
    assert(play_cleared(&saved, i));
    if (!saved.completed) assert(!play_cleared(&saved, i+1));
    printf("%02d  %-18s  %u ticks\n", i+1, rooms[i].name, g->tick);
  }
  assert(p.screen == FINISHED);
}

static void expansion(void) {
  // 1. Snakey (K) is harmless, turns into egg on 1 shot, and blocks Medusa (G) swords.
  Game g = inlet("#.@*K...G.#");
  stride(&g, EAST);
  stride(&g, EAST); // stops against harmless Snakey
  assert(g.outcome == ACTIVE && g.mobs[0].kind == 'K' && g.mobs[0].dir == WEST);
  assert(game_fire(&g));
  ticks(&g, 4);
  assert(g.mobs[0].form == SHELL);
  // Medusa fires swords only when unblocked; Snakey egg blocks her gaze!
  ticks(&g, 40);
  assert(g.outcome == ACTIVE);

  // 2. Stationary Medusa (G) & Don Medusa (W) are immune to shots and fire swords.
  g = inlet("#.@*...G..#");
  stride(&g, EAST);
  assert(game_fire(&g));
  ticks(&g, 20);
  assert(g.mobs[0].form == AWAKE); // immune to egging
  bool saw_sword = false;
  for (int i = 0; i < MAX_BOLTS; ++i) {
    if (g.bolts[i].live && g.bolts[i].hostile && g.bolts[i].sword) saw_sword = true;
  }
  assert(saw_sword || g.outcome == LOST);
  ticks(&g, 20);
  assert(g.outcome == LOST);

  // 3. Don Medusa (W) patrols and fires swords when unblocked.
  g = inlet("#.@*...W..#");
  stride(&g, EAST);
  assert(game_fire(&g));
  ticks(&g, 30);
  assert(g.mobs[0].form == AWAKE);

  // 4. Leeper (L) falls permanently ASLEEP on contact (non-lethal) and resists shots.
  g = inlet("#.@*L.....#");
  stride(&g, EAST);
  stride(&g, EAST);
  assert(g.outcome == ACTIVE && g.mobs[0].form == ASLEEP);
  assert(game_fire(&g));
  ticks(&g, 10);
  assert(g.mobs[0].form == ASLEEP);
  ticks(&g, 200);
  assert(g.mobs[0].form == ASLEEP && g.outcome == ACTIVE);

  // 5. Rocky (Y) charges when lined up and pushes hero non-lethally.
  g = inlet("#..@..Y...#");
  Pos start = g.hero;
  ticks(&g, 60);
  assert(g.outcome == ACTIVE && g.hero.x < start.x);
  assert(g.steps == 0);

  // 6. Water currents drift a floating egg and its riding hero automatically.
  g = inlet("#.@*Krrr..#");
  stride(&g, EAST);
  assert(game_fire(&g));
  ticks(&g, 3);
  stride(&g, EAST);
  stride(&g, EAST); // pushes egg onto r at (5,5)
  stride(&g, EAST); // boards egg raft (current may already carry hero+egg east!)
  int boarded_x = g.hero.x;
  uint32_t boarded_steps = g.steps;
  assert(boarded_x >= 10 && g.hero.x == g.mobs[0].pos.x);
  ticks(&g, 50);
  assert(g.outcome == ACTIVE && g.hero.x > boarded_x && g.hero.x == g.mobs[0].pos.x);
  assert(g.steps == boarded_steps);

  // 7. Cracked bridges (c -> k -> ~) survive two crossings and collapse into water.
  g = inlet("#.@c......#");
  stride(&g, EAST); // enter c
  stride(&g, EAST); // leave c -> k
  assert(g.map[5][3] == 'k' && g.outcome == ACTIVE);
  stride(&g, WEST); // re-enter k
  stride(&g, WEST); // leave k -> ~
  assert(g.map[5][3] == '~' && g.outcome == ACTIVE);
}

static int check_voice(const TuneNote *notes, int count, int repeats, bool articulate) {
  assert(count > 0);
  int ticks = 0;
  int expanded = count * repeats;
  for (int i = 0; i < count; ++i) {
    assert(notes[i].ticks > 0);
    assert(notes[i].midi <= 127);
    assert(notes[i].ticks * TUNE_TICK_MS <= 10000);
    ticks += notes[i].ticks;
    if (articulate && i + 1 < count && notes[i].midi &&
        notes[i + 1].midi == notes[i].midi && notes[i].ticks * TUNE_TICK_MS > 20) {
      ++expanded;
    }
  }
  // The watch takes at most 256 notes in one sequence.
  assert(expanded <= 256);
  return ticks * repeats;
}

static void theme(void) {
  // All four voices must be the same length (192 sixteenth-note ticks), or the loop drifts.
  int lead_ticks = check_voice(tune_lead, tune_lead_count, 1, true);
  int harmony_ticks = check_voice(tune_harmony, tune_harmony_count, 1, true);
  int bass_ticks = check_voice(tune_bass, tune_bass_count, 1, true);
  int drum_ticks = check_voice(tune_drums, tune_drums_count, TUNE_DRUM_REPEATS, false);
  assert(lead_ticks == 192);
  assert(harmony_ticks == lead_ticks);
  assert(bass_ticks == lead_ticks);
  assert(drum_ticks == lead_ticks);
}

static void music_setting(void) {
  // Toggling stays on the pause menu, and starting a room keeps the choice.
  Play p;
  play_begin(&p, 0);
  play_select(&p, true);
  play_back(&p);
  while (p.choice != MUSIC) play_vertical(&p, false, false);
  play_select(&p, true);
  assert(p.music_off && p.screen == PAUSED);
  play_select(&p, true);
  assert(!p.music_off);
  play_select(&p, true);
  play_back(&p);
  play_back(&p);
  while (p.choice != LEAVE) play_vertical(&p, false, false);
  play_select(&p, true);
  play_select(&p, true);
  assert(p.screen == PLAYING && p.music_off);
}

static void touch(Play *p, int x, int y) {
  play_down(p, x, y);
  play_drag(p, x, y, true);
}

static void touch_menus(void) {
  // On the title only the marked areas act. The corner toggles the music.
  Play p;
  play_begin(&p, 0);
  touch(&p, MUTE_LEFT + 5, MUTE_BOTTOM - 5);
  assert(p.screen == HARBOR && p.music_off);
  play_mute(&p);
  assert(!p.music_off);
  touch(&p, 100, ROOMS_TOP - 1);
  assert(p.screen == HARBOR);
  // The black area's halves step back and forward, wrapping round.
  p.unlocked = 2;
  touch(&p, SCREEN_MID, ROOMS_TOP);
  assert(p.screen == HARBOR && p.room == 1);
  touch(&p, SCREEN_MID - 1, PLAY_TOP - 1);
  assert(p.room == 0);
  touch(&p, 10, ROOMS_TOP + 10);
  assert(p.room == 2);
  touch(&p, 190, ROOMS_TOP + 10);
  assert(p.screen == HARBOR && p.room == 0);
  // The trophy opens the scores, where the heading picks rooms the same way.
  touch(&p, SCORES_LEFT, PLAY_TOP);
  assert(p.screen == SCORES);
  touch(&p, 150, 50);
  assert(p.screen == SCORES && p.room == 1);
  touch(&p, 50, 50);
  assert(p.screen == SCORES && p.room == 0);
  touch(&p, 100, 190);
  assert(p.screen == HARBOR);
  play_scores(&p);
  play_back(&p);
  assert(p.screen == HARBOR);
  play_scores(&p);
  play_select(&p, true);
  assert(p.screen == HARBOR);
  p.unlocked = 0;
  // The big button plays.
  touch(&p, SCORES_LEFT - 1, PLAY_TOP);
  assert(p.screen == PLAYING);
  play_mute(&p);
  play_scores(&p);
  assert(!p.music_off && p.screen == PLAYING);
  // In the pause menu the tapped row is the one that runs.
  play_back(&p);
  touch(&p, 100, MENU_TOP + MUSIC * MENU_ROW + 5);
  assert(p.screen == PAUSED && p.choice == MUSIC && p.music_off);
  // Between and outside rows, or sliding away, does nothing.
  touch(&p, 100, MENU_TOP - 1);
  touch(&p, 100, MENU_TOP + CHOICES * MENU_ROW);
  assert(p.screen == PAUSED && p.choice == MUSIC && p.music_off);
  play_down(&p, 100, MENU_TOP + 5);
  assert(p.choice == RESUME);
  play_drag(&p, 100, MENU_TOP + 60, false);
  play_drag(&p, 100, MENU_TOP + 5, true);
  assert(p.screen == PAUSED);
  touch(&p, 100, MENU_TOP + HINT * MENU_ROW);
  assert(p.screen == GUIDE);
  touch(&p, 100, 190);
  assert(p.screen == PLAYING && !p.game.walking);
  // A finger held through a screen change does not press the new screen.
  play_down(&p, 100, 100);
  play_back(&p);
  play_drag(&p, 100, 100, true);
  assert(p.screen == PAUSED);
}

int main(void) {
  music_setting();
  touch_menus();
  touch_walk();
  theme(); buttons(); records();
  input(); terrain(); combat(); tools(); progress(); expansion(); campaign();
  puts("Input, buttons, records, terrain, combat, tools, tries, saves, theme and all island routes passed.");
  return 0;
}
