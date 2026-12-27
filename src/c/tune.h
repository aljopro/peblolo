#pragma once
#include <stdint.h>

// Peblolo's main puzzle theme: 12 bars of 4/4 at ~115 BPM.
// Each bar is 16 sixteenth-note ticks (192 ticks per loop, ~24.96 s).
// Arranged for four NES-style voices: pulse lead, pulse harmony, triangle bass,
// and LFSR noise percussion. Plain data, so host tests compile without the SDK.

// midi is a MIDI note number; 0 is a rest.
typedef struct { uint8_t midi, ticks; } TuneNote;

enum {
  TUNE_TICK_MS = 130,
  TUNE_DRUM_REPEATS = 4,
  TUNE_DRUM_KICK = 46,
  TUNE_DRUM_SNARE = 60,
  TUNE_DRUM_ROLL = 64,
  TUNE_DRUM_HAT = 72
};

extern const TuneNote tune_lead[];
extern const int tune_lead_count;
extern const TuneNote tune_harmony[];
extern const int tune_harmony_count;
extern const TuneNote tune_bass[];
extern const int tune_bass_count;
extern const TuneNote tune_drums[];
extern const int tune_drums_count;
