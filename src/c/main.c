#include <pebble.h>
#include "art.h"
#include "play.h"

#define INK GColorFromHEX(0x000055)
#define DEEP GColorFromHEX(0x005555)
#define SEA GColorFromHEX(0x00aaaa)
#define MINT GColorFromHEX(0x55ffcc)
#define GOLD GColorFromHEX(0xffcc55)
#define PAPER GColorFromHEX(0xffffaa)
#define CORAL GColorFromHEX(0xff5555)
#define SMALL FONT_KEY_GOTHIC_14_BOLD
#define BODY FONT_KEY_GOTHIC_18_BOLD
#define HEAD FONT_KEY_GOTHIC_24_BOLD

enum { SAVE_KEY = 1 };
static Window *window;
static Layer *canvas;
static AppTimer *timer;
static Play play;
static uint32_t saved;
static bool touch;

static void rect(GContext *ctx, GColor color, int x, int y, int w, int h) {
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_rect(ctx, GRect(x,y,w,h), 0, GCornerNone);
}

static void label(GContext *ctx, const char *s, const char *font, GColor color, int y, int h) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, s, fonts_get_system_font(font), GRect(5,y,190,h),
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

static void button(GContext *ctx, const char *s) {
  rect(ctx, SEA, 19, 195, 162, 28);
  rect(ctx, MINT, 19, 192, 162, 28);
  label(ctx, s, BODY, INK, 193, 25);
}

// Seven rows of hand-lettered capitals, with a two-pixel shadow at sunset.
static void title(GContext *ctx) {
  static const uint8_t glyphs[7][7] = {
    {30,17,17,30,16,16,16}, {31,16,16,30,16,16,31}, {30,17,17,30,17,17,30},
    {16,16,16,16,16,16,31}, {14,17,17,17,17,17,14},
    {16,16,16,16,16,16,31}, {14,17,17,17,17,17,14}
  };
  for (int i = 0; i < 7; ++i) for (int y = 0; y < 7; ++y) {
    for (int x = 0; x < 5; ++x) if (glyphs[i][y] & (16 >> x)) {
      int left = 18 + i*24 + x*4, top = 12 + y*4;
      rect(ctx, CORAL, left, top+3, 4, 4);
      rect(ctx, y < 4 ? PAPER : GOLD, left, top, 4, 4);
    }
  }
  for (int i = 0; i < 11; ++i) {
    int x = 7 + i*18, y = 48 + i*31 % 19;
    rect(ctx, PAPER, x, y, 2, 5);
    rect(ctx, PAPER, x-1, y+2, 4, 1);
  }
  rect(ctx, DEEP, 0, 77, 200, 22);
  for (int i = 0; i < 17; ++i) rect(ctx, SEA, (i*47)%195, 79+i*5%19, 10, 2);
  rect(ctx, SEA, 66, 79, 68, 6);
  rect(ctx, MINT, 74, 76, 52, 4);
  art_hero(ctx, 91, 58, EAST);
}

static void guide(GContext *ctx) {
  label(ctx, rooms[play.room].name, HEAD, GOLD, 3, 31);
  label(ctx, rooms[play.room].hint, BODY, GColorWhite, 37, 86);
  rect(ctx, SEA, 14, 127, 172, 1);
  label(ctx, touch ? "Swipe: face   Select: walk\nTap: shoot   Up: tool\nDown: cycle   Back: pause" :
                     "Up / Down: turn\nHold Up: fire   Hold Down: tool\nPause to cycle tools", SMALL, MINT, 133, 57);
  button(ctx, "Resume");
}

static void draw(Layer *layer, GContext *ctx) {
  (void)layer;
  if (play.screen == PLAYING) {
    art_game(ctx, &play.game, play.room, play.lives);
    if (play.notice_left) {
      rect(ctx, INK, 0, 199, 200, 29);
      label(ctx, play.notice, BODY, PAPER, 200, 26);
    }
    return;
  }
  rect(ctx, INK, 0, 0, 200, 228);
  char line[44];
  if (play.screen == HARBOR) {
    title(ctx);
    snprintf(line, sizeof line, "%s  ISLAND %02d / %02d  %s", play.unlocked ? "<" : "",
             play.room+1, room_count, play.unlocked ? ">" : "");
    label(ctx, line, SMALL, MINT, 103, 21);
    label(ctx, rooms[play.room].name, HEAD, GColorWhite, 120, 32);
    label(ctx, touch ? "Swipe to face  /  Select to walk\nTap to shoot  /  Back for help" :
                       "Up / Down to turn\nBack for help", SMALL, PAPER, 151, 39);
    button(ctx, play.completed ? "Select to replay" : "Select to land");
  } else if (play.screen == PAUSED) {
    static const char *const choices[] = {"Resume", "Hint & controls", "Cycle tool", "Restart  (-1 life)", "Island select"};
    label(ctx, "PAUSED", SMALL, MINT, 5, 20);
    label(ctx, rooms[play.room].name, HEAD, PAPER, 21, 34);
    for (int i = 0; i < CHOICES; ++i) {
      bool chosen = play.choice == (Choice)i;
      int y = 62 + i*32;
      if (chosen) rect(ctx, MINT, 15, y, 170, 30);
      label(ctx, choices[i], BODY, chosen ? INK : GColorWhite, y+1, 27);
    }
  } else if (play.screen == GUIDE) guide(ctx);
  else {
    title(ctx);
    if (play.screen == ARRIVAL) {
      label(ctx, "Beacon alight!", HEAD, GOLD, 105, 33);
      label(ctx, rooms[play.room].name, BODY, GColorWhite, 145, 33);
      button(ctx, "Next island");
    } else if (play.screen == FINISHED) {
      label(ctx, "All beacons lit!", HEAD, GOLD, 105, 33);
      label(ctx, "The fleet can sail home.", BODY, GColorWhite, 145, 35);
      button(ctx, "Return to harbor");
    } else {
      label(ctx, play.lives ? "Light lost" : "Out of light", HEAD, GOLD, 105, 33);
      snprintf(line, sizeof line, "%d %s left", play.lives, play.lives == 1 ? "life" : "lives");
      label(ctx, play.lives ? line : "Islands stay unlocked.", BODY, GColorWhite, 145, 35);
      button(ctx, play.lives ? "Try again" : "Return to harbor");
    }
  }
}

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
  uint32_t state = play_checkpoint(&play);
  if (saved != state && persist_write_int(SAVE_KEY, state) > 0) saved = state;
  if (play.screen == PLAYING) {
    if (!timer) timer = app_timer_register(1000/HZ, tick, NULL);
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
  if (!touch && play.screen == PLAYING) {
    game_face(&play.game, (Dir)((play.game.facing + (up ? 3 : 1)) % 4));
  } else play_vertical(&play, up);
  refresh();
}

static void long_press(ClickRecognizerRef ref, void *ctx) {
  (void)ctx;
  if (play.screen != PLAYING) return;
  if (click_recognizer_get_button_id(ref) == BUTTON_ID_UP) play_shoot(&play);
  else play_vertical(&play, true);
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
  if (!touch) {
    window_long_click_subscribe(BUTTON_ID_UP, 350, long_press, NULL);
    window_long_click_subscribe(BUTTON_ID_DOWN, 350, long_press, NULL);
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
