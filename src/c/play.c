#include "play.h"

// Save room boundaries, never live positions or simulation pointers. A saved
// zero life count returns to the harbor rather than bypassing game over.
enum { LIVES = 3, SAVE_TAG = 0x50420000, SWIPE = 15, TAP = 8 };

void play_begin(Play *p, uint32_t save) {
  *p = (Play){.lives=LIVES};
  unsigned unlocked = save & 255, lives = (save >> 8) & 3;
  if ((save & 0xffff0000) != SAVE_TAG || unlocked >= (unsigned)room_count) return;
  // A completed older campaign unlocks the first room added since that save.
  p->completed = (save & 1024) != 0;
  if (p->completed && unlocked + 1 < (unsigned)room_count) {
    ++unlocked;
    p->completed = false;
  }
  p->room = p->unlocked = unlocked;
  if (lives) p->lives = lives;
}

uint32_t play_checkpoint(const Play *p) {
  return SAVE_TAG | (p->completed ? 1024 : 0) | (p->lives << 8) | p->unlocked;
}

bool play_cleared(const Play *p, int room) {
  return room < p->unlocked || (room == p->unlocked && p->completed);
}

// Called only on entry to and exit from PLAYING. The simulation timer sleeps
// in quiet rooms, but time spent thinking in a live room still counts.
void play_clock_transition(Play *p, uint32_t now_ms) {
  if (p->screen == PLAYING) p->started_ms = now_ms;
  else {
    int32_t delta = (int32_t)(now_ms - p->started_ms);
    if (delta > 0) p->elapsed_ms += (uint32_t)delta;
  }
}

void play_record(const Play *p, RoomRecord *r) {
  if (!r->last_steps || p->elapsed_ms < r->fastest_ms) r->fastest_ms = p->elapsed_ms;
  if (!r->last_steps || p->game.steps < r->fewest_steps) r->fewest_steps = p->game.steps;
  r->last_steps = p->game.steps;
  r->last_ms = p->elapsed_ms;
}

static void show(Play *p, Screen screen) {
  p->screen = screen;
  p->game.walking = p->game.step_pending = p->contact = false;
  p->notice_left = 0;
}

static void start(Play *p) {
  // The campaign is static data; all rooms are validated by the route runner.
  game_load(&p->game, &rooms[p->room]);
  p->elapsed_ms = 0;
  show(p, PLAYING);
}

static void lose(Play *p) {
  show(p, --p->lives ? RETRY : OUT_OF_LIGHT);
}

static void resolve(Play *p) {
  if (p->game.outcome == LOST) lose(p);
  else if (p->game.outcome == ESCAPED) {
    if (p->room + 1 == room_count) {
      p->completed = true;
      show(p, FINISHED);
    } else {
      ++p->room;
      if (p->room > p->unlocked) p->unlocked = p->room;
      show(p, ARRIVAL);
    }
  }
}

static void tell(Play *p, const char *text) {
  p->notice = text;
  p->notice_left = HZ;
}

static void cycle(Play *p) {
  static const char *const names[] = {"Bridge", "Hammer", "Arrow"};
  game_cycle(&p->game);
  tell(p, p->game.tools ? names[p->game.selected] : "No powers yet");
}

void play_select(Play *p, bool pressed) {
  if (p->screen == PLAYING) {
    game_walk(&p->game, pressed);
    resolve(p);
  } else if (pressed) {
    switch (p->screen) {
      case PAUSED:
        switch (p->choice) {
          case RESUME: show(p, PLAYING); break;
          case HINT: show(p, GUIDE); break;
          case EQUIP: show(p, PLAYING); cycle(p); break;
          case RESTART: lose(p); if (p->lives) start(p); break;
          case MUSIC: p->music_off = !p->music_off; break;
          case LEAVE: show(p, HARBOR); break;
          default: break;
        }
        break;
      case GUIDE: show(p, PLAYING); break;
      case OUT_OF_LIGHT: case FINISHED:
        p->lives = LIVES;
        show(p, HARBOR);
        break;
      default: start(p); break;
    }
  }
}

void play_vertical(Play *p, bool up, bool twice) {
  if (p->screen == HARBOR) {
    int n = p->unlocked + 1;
    p->room = (p->room + (up ? n-1 : 1)) % n;
  } else if (p->screen == PAUSED) {
    p->choice = (Choice)((p->choice + (up ? CHOICES-1 : 1)) % CHOICES);
  } else if (p->screen == PLAYING) {
    if (!up) game_face(&p->game, (Dir)((p->game.facing + (twice ? 3 : 1)) % 4));
    else if (twice) cycle(p);
    else if (!game_use(&p->game)) tell(p, p->game.tools ? "Align and face target" : "No powers yet");
    else tell(p, "Power used");
  }
}

void play_back(Play *p) {
  if (p->screen == PLAYING) {
    p->choice = RESUME;
    show(p, PAUSED);
  } else if (p->screen == PAUSED || p->screen == GUIDE) show(p, PLAYING);
  else {
    if (!p->lives) p->lives = LIVES;
    show(p, HARBOR);
  }
}

void play_shoot(Play *p) {
  if (p->screen == PLAYING && !game_fire(&p->game)) tell(p, "Find a magic heart");
}

void play_down(Play *p, int x, int y) {
  p->contact = p->screen == PLAYING;
  p->x = x;
  p->y = y;
}

void play_drag(Play *p, int x, int y, bool released) {
  if (!p->contact) return;
  int dx = x - p->x, dy = y - p->y;
  int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
  // Latch one turn immediately. Lift after steering never spends a shot.
  if (ax >= SWIPE || ay >= SWIPE) {
    game_face(&p->game, ax >= ay ? (dx < 0 ? WEST : EAST) : (dy < 0 ? NORTH : SOUTH));
    p->contact = false;
  } else if (released) {
    p->contact = false;
    if (ax <= TAP && ay <= TAP) play_shoot(p);
  }
}

void play_tick(Play *p) {
  if (p->screen != PLAYING) return;
  if (p->notice_left) --p->notice_left;
  game_tick(&p->game);
  resolve(p);
}
