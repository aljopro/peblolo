#include <pebble.h>
#include "art.h"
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

enum { SAVE_KEY = 1 };
static Window *window;
static Layer *canvas;
static AppTimer *timer;
static Play play;
static uint32_t saved;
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

static void guide(GContext *ctx) {
  art_frame(ctx);
  label(ctx, rooms[play.room].name, BODY, GOLD, 22, 26);
  rect(ctx, PEACH, 28, 49, 144, 1);
  label(ctx, rooms[play.room].hint, SMALL, WHITE, 54, 72);
  rect(ctx, BROWN, 28, 128, 144, 1);
  label(ctx, touch ? "Swipe: face  Tap: shoot\nUp: use  2x: cycle\nDown: right  2x: left" :
                     "Select: walk  Hold Up: fire\nUp: use  2x: cycle\nDown: right  2x: left",
        SMALL, CYAN, 130, 48);
  button(ctx, "Resume", 30, 181, 140, 26);
}

static void draw(Layer *layer, GContext *ctx) {
  (void)layer;
  if (play.screen == PLAYING) {
    art_game(ctx, &play.game, play.room, play.lives);
    if (play.notice_left) {
      rect(ctx, BLACK, 0, 200, 200, 28);
      rect(ctx, PEACH, 0, 200, 200, 1);
      label_box(ctx, play.notice, BODY, CREAM, 4, 201, 192, 26, GTextAlignmentCenter);
    }
    return;
  }

  char line[44];
  if (play.screen == HARBOR) {
    art_title(ctx);
    snprintf(line, sizeof line, "%s ROOM %02d / %02d %s",
             play.unlocked ? "<" : "", play.room + 1, room_count, play.unlocked ? ">" : "");
    label_box(ctx, line, SMALL, CYAN, 4, 161, 192, 16, GTextAlignmentCenter);
    label_box(ctx, rooms[play.room].name, BODY, CREAM, 4, 174, 192, 22, GTextAlignmentCenter);
    button(ctx, play.completed ? "Select to replay" : "Select to play", 22, 197, 156, 26);
  } else if (play.screen == PAUSED) {
    static const char *const choices[] = {
      "Resume", "Hint & controls", "Cycle power", "Restart (-1 life)", "Room select"
    };
    art_frame(ctx);
    label(ctx, "PAUSED", BODY, PINK, 22, 24);
    label(ctx, rooms[play.room].name, SMALL, CREAM, 44, 16);
    rect(ctx, PEACH, 28, 62, 144, 1);
    for (int i = 0; i < CHOICES; ++i) {
      bool chosen = play.choice == (Choice)i;
      int y = 69 + i * 26;
      if (chosen) {
        rect(ctx, WHITE, 26, y, 148, 23);
        rect(ctx, MAGENTA, 28, y + 2, 144, 19);
        art_hero(ctx, 29, y + 2, EAST);
        label_box(ctx, choices[i], SMALL, WHITE, 48, y + 3, 122, 18, GTextAlignmentCenter);
      } else {
        label(ctx, choices[i], SMALL, WHITE, y + 3, 18);
      }
    }
    rect(ctx, BROWN, 28, 199, 144, 1);
  } else if (play.screen == GUIDE) {
    guide(ctx);
  } else {
    art_title(ctx);
    if (play.screen == ARRIVAL) {
      label_box(ctx, "Chest claimed!", HEAD, GOLD, 4, 160, 192, 26, GTextAlignmentCenter);
      label_box(ctx, rooms[play.room].name, SMALL, CREAM, 4, 183, 192, 15, GTextAlignmentCenter);
      button(ctx, "Next room", 22, 198, 156, 25);
    } else if (play.screen == FINISHED) {
      label_box(ctx, "All chests claimed!", BODY, GOLD, 4, 161, 192, 22, GTextAlignmentCenter);
      label_box(ctx, "The castle is free!", SMALL, CREAM, 4, 181, 192, 15, GTextAlignmentCenter);
      button(ctx, "Return to title", 22, 198, 156, 25);
    } else {
      label_box(ctx, play.lives ? "Life lost" : "Game over", HEAD, GOLD, 4, 160, 192, 26, GTextAlignmentCenter);
      snprintf(line, sizeof line, "%d %s left", play.lives, play.lives == 1 ? "life" : "lives");
      label_box(ctx, play.lives ? line : "Rooms stay unlocked.", SMALL, CREAM, 4, 183, 192, 15, GTextAlignmentCenter);
      button(ctx, play.lives ? "Try again" : "Return to title", 22, 198, 156, 25);
    }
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
      !g->bridge_base && !play.notice_left) {
    bool flying = false;
    for (int i = 0; i < MAX_BOLTS; ++i) flying |= g->bolts[i].live;
    if (!flying) { layer_mark_dirty(canvas); return; }
  }
  refresh();
}

static void refresh(void) {
  if (gameplay_buttons != (play.screen == PLAYING)) {
    gameplay_buttons = play.screen == PLAYING;
    window_set_click_config_provider(window, configure);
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
  if (play.screen != PLAYING || event->non_navigational) return;
  if (event->type == TouchEvent_Touchdown) play_down(&play, event->x, event->y);
  else {
    play_drag(&play, event->x, event->y, event->type == TouchEvent_Liftoff);
    refresh();
  }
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

static void vertical(ClickRecognizerRef ref, void *ctx) {
  (void)ctx;
  bool up = click_recognizer_get_button_id(ref) == BUTTON_ID_UP;
  play_vertical(&play, up, click_number_of_clicks_counted(ref) == 2);
  refresh();
}

static void long_press(ClickRecognizerRef ref, void *ctx) {
  (void)ref; (void)ctx;
  play_shoot(&play);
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
  window_single_click_subscribe(BUTTON_ID_DOWN, vertical);
  if (gameplay_buttons) {
    // Let the SDK defer the single press so a double never spends a power.
    window_multi_click_subscribe(BUTTON_ID_UP, 2, 2, 230, true, vertical);
    window_multi_click_subscribe(BUTTON_ID_DOWN, 2, 2, 230, true, vertical);
    if (!touch) window_long_click_subscribe(BUTTON_ID_UP, 350, long_press, NULL);
  }
}

static void focus(bool active) {
  if (!active && play.screen == PLAYING) {
    play_back(&play);
    refresh();
  }
}

int main(void) {
  saved = persist_read_int(SAVE_KEY);
  play_begin(&play, saved);
  window = window_create();
  canvas = window_get_root_layer(window);
  layer_set_update_proc(canvas, draw);
  touch = touch_service_is_enabled();
  window_set_touch_bridge_disabled(window, true);
  window_set_click_config_provider(window, configure);
  window_stack_push(window, true);
  if (touch) touch_service_subscribe(touched, NULL);
  app_focus_service_subscribe(focus);
  app_event_loop();
  app_focus_service_unsubscribe();
  if (touch) touch_service_unsubscribe();
  if (timer) app_timer_cancel(timer);
  window_destroy(window);
}
