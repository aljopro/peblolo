#pragma once
#include "game.h"

typedef enum { HARBOR, PLAYING, PAUSED, GUIDE, RETRY, ARRIVAL, FINISHED, SCORES } Screen;
typedef enum { RESUME, HINT, EQUIP, RESTART, MUSIC, LEAVE, CHOICES } Choice;
// Pause menu rows on screen, shared by drawing and touch.
enum { MENU_TOP = 67, MENU_ROW = 23 };
// The title screen's music corner: from here to the top right of the screen.
enum { MUTE_LEFT = 164, MUTE_BOTTOM = 36 };
// Its black lower area: above PLAY_TOP, the left half picks the previous room
// and the right half the next. Below, the button plays and the corner right of
// SCORES_LEFT opens the scores.
enum { ROOMS_TOP = 159, PLAY_TOP = 197, SCORES_LEFT = 172, SCREEN_MID = 100 };
// The scores screen's room heading, split the same way.
enum { HEADING_BOTTOM = 86 };
// Deaths are counted per room until it is cleared. The try count stops at
// MAX_TRIES so it always fits the status bar.
enum { ROOM_SLOTS = 32, MAX_TRIES = 99 };
// Stored per room, independently of the campaign checkpoint. New fields go at
// the end, so records saved before them can still be read.
typedef struct {
  uint32_t last_ms, last_steps;
  uint32_t fastest_ms, fewest_steps;
  uint32_t last_tries, fewest_tries; // Zero when never recorded.
} RoomRecord;

typedef struct {
  Game game;
  uint32_t started_ms, elapsed_ms;
  Screen screen;
  Choice choice;
  uint8_t room, unlocked;
  uint8_t took; // Tries the last cleared room needed.
  uint8_t deaths[ROOM_SLOTS];
  bool completed, contact, music_off;
  uint8_t spin; // Ticks until a held Down button turns again.
  uint8_t touch_wait; // Ticks until a resting finger starts walking.
  bool touch_walking;
  int16_t x, y;
  const char *notice;
  uint8_t notice_left;
} Play;

void play_begin(Play *p, uint32_t save);
uint32_t play_checkpoint(const Play *p);
unsigned play_try(const Play *p); // Which try at the selected room this is.
bool play_cleared(const Play *p, int room);
void play_clock_transition(Play *p, uint32_t now_ms);
void play_record(const Play *p, RoomRecord *record);
void play_select(Play *p, bool pressed);
void play_vertical(Play *p, bool up, bool twice);
void play_turn(Play *p, bool pressed); // The Down button, while in a room.
void play_back(Play *p);
void play_mute(Play *p); // Music on or off, from the title screen.
void play_scores(Play *p); // Open the selected room's scores, from the title.
void play_down(Play *p, int x, int y);
void play_drag(Play *p, int x, int y, bool released);
void play_tick(Play *p);
