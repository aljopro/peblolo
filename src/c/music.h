#pragma once
#include <stdbool.h>

// Loops the theme while it is enabled, the app has focus and the watch is not
// muted.
void music_start(void);
void music_enable(bool on);
void music_focus(bool active);
void music_stop(void);
