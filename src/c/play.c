#include "play.h"

// Save room boundaries, never live positions or simulation pointers.
enum { SAVE_TAG = 0x50420000, SWIPE = 15, TAP = 8 };
// A held Down button turns again every TURN_SPIN, which leaves time to see the
// direction and let go.
enum { TURN_SPIN = HZ * 3 / 5 };
// A finger resting this long walks. Sooner than this it may still be a swipe.
enum { TOUCH_WAIT = HZ * 3 / 20 };

void play_begin(Play *p, uint32_t save) {
  *p = (Play){0};
  // Bits 8 and 9 once held a life count, and are ignored.
  unsigned unlocked = save & 255;
  if ((save & 0xffff0000) != SAVE_TAG || unlocked >= (unsigned)room_count) return;
  // A completed older campaign unlocks the first room added since that save.
  p->completed = (save & 1024) != 0;
  if (p->completed && unlocked + 1 < (unsigned)room_count) {
    ++unlocked;
    p->completed = false;
  }
  p->room = p->unlocked = unlocked;
}

uint32_t play_checkpoint(const Play *p) {
  return SAVE_TAG | (p->completed ? 1024 : 0) | p->unlocked;
}

unsigned play_try(const Play *p) {
  return p->deaths[p->room] + 1u;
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
  if (!r->fewest_tries || p->took < r->fewest_tries) r->fewest_tries = p->took;
  r->last_tries = p->took;
  r->last_steps = p->game.steps;
  r->last_ms = p->elapsed_ms;
}

static void show(Play *p, Screen screen) {
  p->screen = screen;
  p->game.walking = p->game.step_pending = p->contact = false;
  p->spin = 0;
  p->touch_wait = 0;
  p->touch_walking = false;
  p->notice_left = 0;
}

static void start(Play *p) {
  // The campaign is static data; all rooms are validated by the route runner.
  game_load(&p->game, &rooms[p->room]);
  p->elapsed_ms = 0;
  show(p, PLAYING);
}

static void lose(Play *p) {
  if (play_try(p) < MAX_TRIES) ++p->deaths[p->room];
  show(p, RETRY);
}

static void resolve(Play *p) {
  if (p->game.outcome == LOST) lose(p);
  else if (p->game.outcome == ESCAPED) {
    p->took = (uint8_t)play_try(p);
    p->deaths[p->room] = 0;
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
  static const char *const names[] = {"Bridge", "Hammer", "Arrow", "Shot"};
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
          case RESTART: lose(p); start(p); break;
          case MUSIC: p->music_off = !p->music_off; break;
          case LEAVE: show(p, HARBOR); break;
          default: break;
        }
        break;
      case GUIDE: show(p, PLAYING); break;
      case SCORES: show(p, HARBOR); break;
      case FINISHED:
        show(p, HARBOR);
        break;
      default: start(p); break;
    }
  }
}

void play_vertical(Play *p, bool up, bool twice) {
  if (p->screen == HARBOR || p->screen == SCORES) {
    int n = p->unlocked + 1;
    p->room = (p->room + (up ? n-1 : 1)) % n;
  } else if (p->screen == PAUSED) {
    p->choice = (Choice)((p->choice + (up ? CHOICES-1 : 1)) % CHOICES);
  } else if (p->screen == PLAYING) {
    if (!up) return; // Down is play_turn: it acts on press, not on click.
    // With one tool there is nothing to switch to, so a quick pair still uses it.
    bool shot = p->game.selected == SHOT;
    if (twice && (p->game.tools & (p->game.tools - 1))) cycle(p);
    else if (!game_use(&p->game)) tell(p, p->game.tools ? "Align and face target" : "No powers yet");
    else if (!shot) tell(p, "Power used");
  }
}

static void turn_right(Play *p) {
  game_face(&p->game, (Dir)((p->game.facing + 1) % 4));
}

void play_turn(Play *p, bool pressed) {
  p->spin = 0;
  if (!pressed || p->screen != PLAYING) return;
  turn_right(p);
  p->spin = TURN_SPIN;
}

void play_back(Play *p) {
  if (p->screen == PLAYING) {
    p->choice = RESUME;
    show(p, PAUSED);
  } else if (p->screen == PAUSED || p->screen == GUIDE) show(p, PLAYING);
  else show(p, HARBOR);
}

void play_mute(Play *p) {
  if (p->screen == HARBOR) p->music_off = !p->music_off;
}

void play_scores(Play *p) {
  if (p->screen == HARBOR) show(p, SCORES);
}

// The pause menu row under a point, or -1.
static int menu_row(int y) {
  if (y < MENU_TOP || y >= MENU_TOP + CHOICES * MENU_ROW) return -1;
  return (y - MENU_TOP) / MENU_ROW;
}

static void touch_stop(Play *p) {
  if (p->touch_walking) game_walk(&p->game, false);
  p->touch_walking = false;
  p->touch_wait = 0;
}

void play_down(Play *p, int x, int y) {
  touch_stop(p);
  if (p->screen == PLAYING) p->touch_wait = TOUCH_WAIT;
  p->contact = true;
  p->x = x;
  p->y = y;
  // Highlight the row under the finger before it lifts.
  if (p->screen == PAUSED && menu_row(y) >= 0) p->choice = (Choice)menu_row(y);
}

// A tap on a menu screen, judged by where the finger came down.
static void tap(Play *p) {
  bool left = p->x < SCREEN_MID;
  if (p->screen == HARBOR) {
    if (p->x >= MUTE_LEFT && p->y < MUTE_BOTTOM) play_mute(p);
    else if (p->y < ROOMS_TOP) return; // The artwork is not a button.
    else if (p->y < PLAY_TOP) play_vertical(p, left, false);
    else if (p->x >= SCORES_LEFT) play_scores(p);
    else play_select(p, true);
    return;
  }
  if (p->screen == SCORES && p->y < HEADING_BOTTOM) {
    play_vertical(p, left, false);
    return;
  }
  if (p->screen == PAUSED) {
    if (menu_row(p->y) < 0) return;
    p->choice = (Choice)menu_row(p->y);
  }
  // Every other screen has one button, so anywhere presses it.
  play_select(p, true);
}

void play_drag(Play *p, int x, int y, bool released) {
  if (!p->contact) return;
  int dx = x - p->x, dy = y - p->y;
  int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
  if (p->screen != PLAYING) {
    // Menus act on a tap; sliding away cancels it.
    if (ax >= SWIPE || ay >= SWIPE) p->contact = false;
    else if (released) {
      p->contact = false;
      tap(p);
    }
    return;
  }
  // Once walking, the finger may wander; only lifting it stops.
  if (p->touch_walking) {
    if (released) {
      p->contact = false;
      touch_stop(p);
    }
    return;
  }
  // A swipe turns. It never walks, however slowly the finger sets off.
  if (ax >= SWIPE || ay >= SWIPE) {
    game_face(&p->game, ax >= ay ? (dx < 0 ? WEST : EAST) : (dy < 0 ? NORTH : SOUTH));
    p->contact = false;
    p->touch_wait = 0;
    return;
  }
  bool still = ax <= TAP && ay <= TAP;
  if (released) {
    p->contact = false;
    // Lifted before the wait was up: a tap, which is one half-step.
    if (p->touch_wait && still) {
      game_walk(&p->game, true);
      game_walk(&p->game, false);
      resolve(p);
    }
    p->touch_wait = 0;
  } else if (!still) p->touch_wait = 0;
}

void play_tick(Play *p) {
  if (p->screen != PLAYING) return;
  if (p->notice_left) --p->notice_left;
  if (p->spin && !--p->spin) {
    turn_right(p);
    p->spin = TURN_SPIN;
  }
  if (p->touch_wait && !--p->touch_wait && p->contact) {
    p->touch_walking = true;
    game_walk(&p->game, true);
  }
  game_tick(&p->game);
  resolve(p);
}
