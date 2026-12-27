#pragma once
#include "game.h"

typedef enum { HARBOR, PLAYING, PAUSED, GUIDE, RETRY, OUT_OF_LIGHT, ARRIVAL, FINISHED } Screen;
typedef enum { RESUME, HINT, EQUIP, RESTART, MUSIC, LEAVE, CHOICES } Choice;
// Stored per room, independently of the campaign checkpoint.
typedef struct {
  uint32_t last_ms, last_steps;
  uint32_t fastest_ms, fewest_steps;
} RoomRecord;

typedef struct {
  Game game;
  uint32_t started_ms, elapsed_ms;
  Screen screen;
  Choice choice;
  uint8_t room, unlocked, lives;
  bool completed, contact, music_off;
  int16_t x, y;
  const char *notice;
  uint8_t notice_left;
} Play;

void play_begin(Play *p, uint32_t save);
uint32_t play_checkpoint(const Play *p);
bool play_cleared(const Play *p, int room);
void play_clock_transition(Play *p, uint32_t now_ms);
void play_record(const Play *p, RoomRecord *record);
void play_select(Play *p, bool pressed);
void play_vertical(Play *p, bool up, bool twice);
void play_back(Play *p);
void play_down(Play *p, int x, int y);
void play_drag(Play *p, int x, int y, bool released);
void play_shoot(Play *p);
void play_tick(Play *p);
