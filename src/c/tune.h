#pragma once
#include <stdint.h>

// Peblolo's original theme: 16 bars of swung 4/4 at 150 beats a minute.
// A beat is three ticks, so a long-short pair (2 + 1) gives the bounce.
// Plain data, so the host tests can check it without the Pebble SDK.

// midi is a MIDI note number; 0 is a rest.
typedef struct { uint8_t midi, ticks; } TuneNote;
// Half a bar of bass: root, rest, root an octave up, fifth, rest, octave again.
typedef struct { uint8_t root, fifth; } TuneBass;

enum { TUNE_TICK_MS = 133, TUNE_BASS_STEPS = 6 };

extern const TuneNote tune_melody[];
extern const int tune_melody_count;
extern const TuneBass tune_bass[];
extern const int tune_bass_count;
