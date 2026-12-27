#include <pebble.h>
#include "art.h"
#include "music.h"
#include "play.h"

// Exact Pebble Time 2 (emery) 64-color RGB222 palette
#define BLACK   GColorFromHEX(0x000000)
#define WHITE   GColorFromHEX(0xFFFFFF)
#define MAGENTA GColorFromHEX(0xFF0055)
#define PINK    GColorFromHEX(0xFF55AA)
#define PEACH   GColorFromHEX(0xFFAA55)
#define BROWN   GColorFromHEX(0xAA5500)
#define GOLD    GColorFromHEX(0xFFFF55)
#define CREAM   GColorFromHEX(0xFFFFAA)
#define CYAN    GColorFromHEX(0x55FFFF)

#define SMALL FONT_KEY_GOTHIC_14_BOLD
#define BODY  FONT_KEY_GOTHIC_18_BOLD
#define HEAD  FONT_KEY_GOTHIC_24_BOLD

enum { SAVE_KEY = 1, MUSIC_OFF_KEY = 2, DEATHS_KEY = 3, RECORD_BASE = 100 };
static RoomRecord record;
static int record_room = -1;
static bool record_saved;
static Window *window;
static Layer *canvas;
static AppTimer *timer;
static Play play;
static uint32_t saved;
static bool saved_music_off;
static uint8_t saved_deaths[ROOM_SLOTS];
static bool touch;

static void rect(GContext *ctx, GColor color, int x, int y, int w, int h) {
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_rect(ctx, GRect(x, y, w, h), 0, GCornerNone);
}

static void label_box(GContext *ctx, const char *s, const char *font, GColor color,
                      int x, int y, int w, int h, GTextAlignment align) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, s, fonts_get_system_font(font), GRect(x, y, w, h),
                     GTextOverflowModeWordWrap, align, NULL);
}

static void label(GContext *ctx, const char *s, const char *font, GColor color, int y, int h) {
  label_box(ctx, s, font, color, 20, y, 160, h, GTextAlignmentCenter);
}

static void button(GContext *ctx, const char *s, int x, int y, int w, int h) {
  rect(ctx, WHITE, x, y, w, h);
  rect(ctx, MAGENTA, x + 2, y + 2, w - 4, h - 4);
  label_box(ctx, s, BODY, WHITE, x + 2, y + (h - 24) / 2, w - 4, 24, GTextAlignmentCenter);
}

// The note's head, stem and flag, at an offset from its top-left corner.
static void note_shape(GContext *ctx, GColor color, int x, int y) {
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_circle(ctx, GPoint(x + 5, y + 12), 3);
  rect(ctx, color, x + 7, y + 1, 2, 12);
  rect(ctx, color, x + 9, y + 2, 3, 3);
  rect(ctx, color, x + 11, y + 5, 2, 3);
}

// A music note beside the Up button, struck through when the music is off.
static void music_icon(GContext *ctx, int x, int y, bool on) {
  note_shape(ctx, BLACK, x + 2, y + 2); // Shadowed like the title, to read on sky.
  note_shape(ctx, on ? WHITE : GColorFromHEX(0x555555), x, y);
  if (!on) {
    graphics_context_set_stroke_color(ctx, MAGENTA);
    graphics_context_set_stroke_width(ctx, 3);
    graphics_draw_line(ctx, GPoint(x + 1, y + 1), GPoint(x + 14, y + 15));
    graphics_context_set_stroke_width(ctx, 1);
  }
}

// Marks a cleared room. Eleven pixels square.
static void star(GContext *ctx, int x, int y) {
  static const uint16_t rows[11] = {0x020, 0x020, 0x070, 0x070, 0x7FF, 0x3FE,
                                    0x1FC, 0x1FC, 0x3DE, 0x38E, 0x202};
  for (int r = 0; r < 11; ++r) {
    for (int c = 0; c < 11; ++c) {
      if (rows[r] & (0x400 >> c)) rect(ctx, GOLD, x + c, y + r, 1, 1);
    }
  }
}

// A trophy beside the Down button, which opens the scores.
static void trophy(GContext *ctx, int x, int y) {
  rect(ctx, GOLD, x + 3, y, 9, 6);       // Cup.
  rect(ctx, GOLD, x + 5, y + 6, 5, 2);
  rect(ctx, GOLD, x + 1, y + 1, 2, 1);   // Handles.
  rect(ctx, GOLD, x + 1, y + 2, 1, 3);
  rect(ctx, GOLD, x + 2, y + 4, 1, 1);
  rect(ctx, GOLD, x + 12, y + 1, 2, 1);
  rect(ctx, GOLD, x + 13, y + 2, 1, 3);
  rect(ctx, GOLD, x + 12, y + 4, 1, 1);
  rect(ctx, PEACH, x + 6, y + 8, 3, 3);  // Stem and base.
  rect(ctx, PEACH, x + 3, y + 11, 9, 3);
}

// A centered line, with a star after it for a cleared room.
static void starred(GContext *ctx, const char *s, const char *font, GColor color,
                    int y, int h, bool cleared) {
  label_box(ctx, s, font, color, 4, y, 192, h, GTextAlignmentCenter);
  if (!cleared) return;
  GSize size = graphics_text_layout_get_content_size(
      s, fonts_get_system_font(font), GRect(0, 0, 192, h),
      GTextOverflowModeWordWrap, GTextAlignmentCenter);
  star(ctx, 100 + size.w / 2 + 4, y + 4);
}

// The button on a brick-framed screen, with room between it and the walls.
static void frame_button(GContext *ctx, const char *s) {
  button(ctx, s, 36, 173, 128, 24);
}

static void guide(GContext *ctx) {
  art_frame(ctx);
  label(ctx, rooms[play.room].name, BODY, GOLD, 22, 26);
  rect(ctx, PEACH, 28, 49, 144, 1);
  label(ctx, rooms[play.room].hint, SMALL, WHITE, 52, 64);
  rect(ctx, BROWN, 28, 118, 144, 1);
  label(ctx, touch ? "Swipe: face  Hold: walk\nUp: use  2x: cycle\nDown: turn  Hold: spin" :
                     "Select: walk\nUp: use  2x: cycle\nDown: turn  Hold: spin",
        SMALL, CYAN, 121, 48);
  frame_button(ctx, "Resume");
}

static void stats(GContext *ctx, uint32_t ms, uint32_t steps, int y) {
  char line[44];
  snprintf(line, sizeof line, "%02u:%02u  %u steps  try %u",
           (unsigned)(ms / 60000), (unsigned)(ms / 1000 % 60), (unsigned)steps, play_try(&play));
  label(ctx, line, SMALL, WHITE, y, 18);
}

static void cell(GContext *ctx, const char *s, GColor color, int x, int y, int w) {
  label_box(ctx, s, SMALL, color, x, y, w, 18, GTextAlignmentRight);
}

static void time_cell(GContext *ctx, uint32_t ms, int x, int y, int w) {
  char text[12];
  snprintf(text, sizeof text, "%02u:%02u", (unsigned)(ms / 60000), (unsigned)(ms / 1000 % 60));
  cell(ctx, text, WHITE, x, y, w);
}

// Records saved before tries were counted have none to show.
static void count_cell(GContext *ctx, uint32_t n, int x, int y, int w) {
  char text[12] = "-";
  if (n) snprintf(text, sizeof text, "%u", (unsigned)n);
  cell(ctx, text, WHITE, x, y, w);
}

// The last clear beside the best of each, in 68 pixels.
static void record_table(GContext *ctx, int y) {
  static const char *const names[] = {"Time", "Steps", "Tries"};
  cell(ctx, "Last", PINK, 82, y, 40);
  cell(ctx, "Best", PINK, 128, y, 40);
  for (int i = 0; i < 3; ++i) {
    label_box(ctx, names[i], SMALL, CYAN, 34, y + 17 * (i + 1), 48, 18, GTextAlignmentLeft);
  }
  time_cell(ctx, record.last_ms, 82, y + 17, 40);
  time_cell(ctx, record.fastest_ms, 128, y + 17, 40);
  count_cell(ctx, record.last_steps, 82, y + 34, 40);
  count_cell(ctx, record.fewest_steps, 128, y + 34, 40);
  count_cell(ctx, record.last_tries, 82, y + 51, 40);
  count_cell(ctx, record.fewest_tries, 128, y + 51, 40);
}

static void scores(GContext *ctx) {
  bool cleared = play_cleared(&play, play.room);
  char line[44];
  art_frame(ctx);
  label(ctx, "SCORES", BODY, PINK, 22, 24);
  snprintf(line, sizeof line, "%s ROOM %02d / %02d %s", play.unlocked ? "<" : "",
           play.room + 1, room_count, play.unlocked ? ">" : "");
  starred(ctx, line, SMALL, cleared ? GOLD : CYAN, 44, 16, cleared);
  label(ctx, rooms[play.room].name, BODY, CREAM, 59, 24);
  rect(ctx, PEACH, 28, 86, 144, 1);
  if (cleared && record.last_steps) {
    record_table(ctx, 95);
  } else {
    label(ctx, cleared ? "Replay to set a record" : "Not cleared yet", SMALL, CYAN, 116, 34);
  }
  frame_button(ctx, "Back");
}

static void results(GContext *ctx) {
  bool final = play.screen == FINISHED;
  art_frame(ctx);
  label(ctx, final ? "Castle clear!" : "Room clear!", HEAD, GOLD, 19, 30);
  label(ctx, rooms[record_room].name, BODY, CREAM, 47, 24);
  rect(ctx, PEACH, 28, 73, 144, 1);
  record_table(ctx, 75);
  rect(ctx, BROWN, 28, 146, 144, 1);
  label(ctx, !record_saved ? "Record not saved" : final ? "All chests claimed!" :
             rooms[play.room].name, SMALL, record_saved ? CREAM : PINK, 149, 18);
  frame_button(ctx, final ? "Return to title" : "Next room");
}

static void draw(Layer *layer, GContext *ctx) {
  (void)layer;
  if (play.screen == PLAYING) {
    art_game(ctx, &play.game, play.room, (int)play_try(&play));
    if (play.notice_left) {
      rect(ctx, BLACK, 0, 200, 200, 28);
      rect(ctx, PEACH, 0, 200, 200, 1);
      label_box(ctx, play.notice, BODY, CREAM, 4, 201, 192, 26, GTextAlignmentCenter);
    }
    return;
  }

  char line[44];
  if (play.screen == HARBOR) {
    bool cleared = play_cleared(&play, play.room);
    art_title(ctx);
    snprintf(line, sizeof line, "%s ROOM %02d / %02d %s", play.unlocked ? "<" : "",
             play.room + 1, room_count, play.unlocked ? ">" : "");
    starred(ctx, line, SMALL, cleared ? GOLD : CYAN, 161, 16, cleared);
    label_box(ctx, rooms[play.room].name, BODY, CREAM, 4, 173, 192, 22, GTextAlignmentCenter);
    button(ctx, cleared ? "Select to replay" : "Select to play", 30, 197, 140, 26);
    trophy(ctx, 178, 203);
    music_icon(ctx, 180, 6, !play.music_off);
  } else if (play.screen == PAUSED) {
    static const char *const choices[] = {
      "Resume", "Hint & controls", "Cycle power", "Restart room", "Music: On",
      "Room select"
    };
    art_frame(ctx);
    label(ctx, "PAUSED", BODY, PINK, 22, 24);
    stats(ctx, play.elapsed_ms, play.game.steps, 43);
    rect(ctx, PEACH, 28, 62, 144, 1);
    for (int i = 0; i < CHOICES; ++i) {
      bool chosen = play.choice == (Choice)i;
      int y = MENU_TOP + i * MENU_ROW;
      const char *text = i == MUSIC && play.music_off ? "Music: Off" : choices[i];
      if (chosen) {
        rect(ctx, WHITE, 26, y, 148, 22);
        rect(ctx, MAGENTA, 28, y + 2, 144, 18);
        art_hero(ctx, 29, y + 2, EAST);
        label_box(ctx, text, SMALL, WHITE, 48, y + 2, 122, 18, GTextAlignmentCenter);
      } else {
        label(ctx, text, SMALL, WHITE, y + 2, 18);
      }
    }
    rect(ctx, BROWN, 28, 207, 144, 1);
  } else if (play.screen == SCORES) {
    scores(ctx);
  } else if (play.screen == GUIDE) {
    guide(ctx);
  } else if (play.screen == ARRIVAL || play.screen == FINISHED) {
    results(ctx);
  } else {
    art_title(ctx);
    label_box(ctx, "Oh no!", HEAD, GOLD, 4, 154, 192, 26, GTextAlignmentCenter);
    snprintf(line, sizeof line, "Next up: try %u", play_try(&play));
    label_box(ctx, line, SMALL, CREAM, 4, 179, 192, 15, GTextAlignmentCenter);
    button(ctx, "Try again", 22, 200, 156, 24);
  }
}

static void configure(void *context);
static bool gameplay_buttons;
static void refresh(void);
static void tick(void *unused) {
  (void)unused;
  timer = NULL;
  Game *g = &play.game;
  play_tick(&play);
  if (play.screen == PLAYING && !g->walking && !g->cooldown && !g->nmobs &&
      !g->bridge_base && !play.notice_left && !play.spin && !play.touch_wait) {
    bool flying = false;
    for (int i = 0; i < MAX_BOLTS; ++i) flying |= g->bolts[i].live;
    if (!flying) { layer_mark_dirty(canvas); return; }
  }
  refresh();
}

static void load_record(int room) {
  if (record_room == room) return;
  record_room = room;
  record = (RoomRecord){0};
  int size = persist_read_data(RECORD_BASE + room, &record, sizeof record);
  // Older records stop before the try counts, which then stay zero.
  if (size != sizeof record && size != offsetof(RoomRecord, last_tries))
    record = (RoomRecord){0};
}

static void refresh(void) {
  if (play.screen == HARBOR || play.screen == SCORES) load_record(play.room);
  if (gameplay_buttons != (play.screen == PLAYING)) {
    time_t seconds;
    uint16_t ms = time_ms(&seconds, NULL);
    play_clock_transition(&play, (uint32_t)seconds * 1000u + ms);
    if (play.screen == ARRIVAL || play.screen == FINISHED) {
      // ARRIVAL has already advanced the selector, FINISHED has not.
      load_record(play.room - (play.screen == ARRIVAL));
      play_record(&play, &record);
      record_saved = persist_write_data(RECORD_BASE + record_room, &record, sizeof record) == sizeof record;
    }
    gameplay_buttons = play.screen == PLAYING;
    window_set_click_config_provider(window, configure);
  }
  if (saved_music_off != play.music_off) {
    saved_music_off = play.music_off;
    persist_write_bool(MUSIC_OFF_KEY, saved_music_off);
    music_enable(!saved_music_off);
  }
  if (memcmp(saved_deaths, play.deaths, sizeof saved_deaths) &&
      persist_write_data(DEATHS_KEY, play.deaths, sizeof play.deaths) == sizeof play.deaths) {
    memcpy(saved_deaths, play.deaths, sizeof saved_deaths);
  }
  uint32_t state = play_checkpoint(&play);
  if (saved != state && persist_write_int(SAVE_KEY, state) > 0) saved = state;
  if (play.screen == PLAYING) {
    if (!timer) timer = app_timer_register(1000 / HZ, tick, NULL);
  } else if (timer) {
    app_timer_cancel(timer);
    timer = NULL;
  }
  layer_mark_dirty(canvas);
}

static void touched(const TouchEvent *event, void *context) {
  (void)context;
  if (event->non_navigational) return;
  if (event->type == TouchEvent_Touchdown) play_down(&play, event->x, event->y);
  else play_drag(&play, event->x, event->y, event->type == TouchEvent_Liftoff);
  refresh();
}

static void select_pressed(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  play_select(&play, true);
  refresh();
}

static void select_released(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  play_select(&play, false);
  refresh();
}

static void down_pressed(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  play_turn(&play, true);
  refresh();
}

static void down_released(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  play_turn(&play, false);
  refresh();
}

static void vertical(ClickRecognizerRef ref, void *ctx) {
  (void)ctx;
  bool up = click_recognizer_get_button_id(ref) == BUTTON_ID_UP;
  play_vertical(&play, up, click_number_of_clicks_counted(ref) == 2);
  refresh();
}

static void mute(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  play_mute(&play);
  refresh();
}

static void show_scores(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  play_scores(&play);
  refresh();
}

static void back(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  if (play.screen == HARBOR) { window_stack_pop(true); return; }
  play_back(&play);
  refresh();
}

static void configure(void *context) {
  (void)context;
  window_raw_click_subscribe(BUTTON_ID_SELECT, select_pressed, select_released, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, back);
  window_single_click_subscribe(BUTTON_ID_UP, vertical);
  if (!gameplay_buttons) {
    window_single_click_subscribe(BUTTON_ID_DOWN, vertical);
    window_long_click_subscribe(BUTTON_ID_UP, 500, mute, NULL);
    window_long_click_subscribe(BUTTON_ID_DOWN, 500, show_scores, NULL);
  } else {
    window_raw_click_subscribe(BUTTON_ID_DOWN, down_pressed, down_released, NULL);
    // Let the SDK defer the single press so a double never spends a power.
    window_multi_click_subscribe(BUTTON_ID_UP, 2, 2, 230, true, vertical);
  }
}

static void focus(bool active) {
  music_focus(active);
  if (!active && play.screen == PLAYING) {
    play_back(&play);
    refresh();
  }
}

int main(void) {
  saved = persist_read_int(SAVE_KEY);
  play_begin(&play, saved);
  persist_read_data(DEATHS_KEY, play.deaths, sizeof play.deaths);
  memcpy(saved_deaths, play.deaths, sizeof saved_deaths);
  play.music_off = saved_music_off = persist_read_bool(MUSIC_OFF_KEY);
  music_enable(!play.music_off);
  load_record(play.room);
  window = window_create();
  canvas = window_get_root_layer(window);
  layer_set_update_proc(canvas, draw);
  touch = touch_service_is_enabled();
  window_set_touch_bridge_disabled(window, true);
  window_set_click_config_provider(window, configure);
  window_stack_push(window, true);
  if (touch) touch_service_subscribe(touched, NULL);
  app_focus_service_subscribe(focus);
  music_start();
  app_event_loop();
  music_stop();
  app_focus_service_unsubscribe();
  if (touch) touch_service_unsubscribe();
  if (timer) app_timer_cancel(timer);
  window_destroy(window);
}
