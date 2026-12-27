#include "tune.h"

enum {
  REST = 0,
  D2 = 38, DS2 = 39, F2 = 41, FS2 = 42, G2 = 43, A2 = 45, AS2 = 46, B2 = 47,
  C3 = 48, D3 = 50, DS3 = 51, E3 = 52, F3 = 53, FS3 = 54, G3 = 55, A3 = 57, B3 = 59,
  C4 = 60, CS4 = 61, D4 = 62, E4 = 64, F4 = 65, FS4 = 66, G4 = 67, GS4 = 68, A4 = 69, AS4 = 70, B4 = 71,
  C5 = 72, CS5 = 73, D5 = 74, DS5 = 75, E5 = 76, F5 = 77, FS5 = 78, G5 = 79,
  KICK = TUNE_DRUM_KICK,
  SNARE = TUNE_DRUM_SNARE,
  ROLL = TUNE_DRUM_ROLL,
  HAT = TUNE_DRUM_HAT
};

// Pulse 1 (lead): Track 6, 12 bars (192 sixteenth-note ticks).
const TuneNote tune_lead[] = {
  // Bar 1
  {G4,1}, {REST,1}, {D4,1}, {FS4,1}, {E4,1}, {FS4,1}, {G4,1}, {REST,1}, {D4,1}, {FS4,1}, {E4,1}, {FS4,1}, {G4,1}, {REST,1}, {D4,1}, {G4,1},
  // Bar 2
  {REST,1}, {B4,1}, {D5,3}, {E5,3}, {F5,1}, {REST,1}, {C5,1}, {E5,1}, {D5,1}, {E5,1}, {F5,1}, {REST,1},
  // Bar 3
  {C5,1}, {E5,1}, {D5,1}, {E5,1}, {F5,1}, {REST,1}, {F5,1}, {E5,1}, {D5,1}, {C5,1}, {D5,5}, {D4,1},
  // Bar 4
  {G4,1}, {REST,1}, {D4,1}, {FS4,1}, {E4,1}, {FS4,1}, {G4,1}, {REST,1}, {D4,1}, {FS4,1}, {E4,1}, {FS4,1}, {G4,1}, {REST,1}, {D4,1}, {G4,1},
  // Bar 5
  {REST,1}, {B4,1}, {D5,3}, {E5,3}, {F5,1}, {REST,1}, {C5,1}, {E5,1}, {D5,1}, {E5,1}, {F5,1}, {REST,1},
  // Bar 6
  {C5,1}, {E5,1}, {D5,1}, {E5,1}, {F5,1}, {REST,1}, {F5,1}, {FS5,1}, {D5,1}, {FS5,1}, {G5,2}, {REST,1}, {G4,1}, {B4,1}, {D5,1},
  // Bar 7
  {E5,1}, {REST,1}, {DS5,1}, {E5,1}, {REST,1}, {DS5,1}, {E5,3}, {FS5,3}, {D5,1}, {REST,1}, {CS5,1}, {D5,6},
  // Bar 8
  {G4,1}, {A4,1}, {B4,1}, {C5,1}, {REST,1}, {B4,1}, {C5,1}, {REST,1}, {B4,1}, {C5,3},
  // Bar 9
  {D5,1}, {REST,1}, {C5,1}, {B4,1}, {REST,1}, {AS4,1}, {B4,1}, {REST,1}, {C5,1}, {D5,5}, {G4,1},
  // Bar 10
  {DS5,1}, {REST,1}, {D5,1}, {DS5,1}, {REST,1}, {G5,1}, {F5,3}, {DS5,3}, {D5,1}, {REST,1}, {CS5,1}, {D5,6},
  // Bar 11
  {C5,2}, {AS4,1}, {A4,1}, {REST,1}, {GS4,1}, {A4,1}, {REST,1}, {CS5,1}, {E5,3},
  // Bar 12
  {FS5,3}, {D5,11}, {D4,1},
};
const int tune_lead_count = sizeof tune_lead / sizeof *tune_lead;

// Pulse 2 (harmony): Track 3, 12 bars (192 sixteenth-note ticks).
const TuneNote tune_harmony[] = {
  // Bar 1
  {B3,1}, {REST,1}, {B3,1}, {C4,1}, {REST,2}, {B3,1}, {REST,1}, {B3,1}, {D4,1}, {REST,1}, {C4,1}, {B3,1}, {REST,1}, {B3,1}, {D4,1},
  // Bar 2
  {REST,1}, {G4,1}, {B4,3}, {B4,3}, {A4,1}, {REST,1}, {A4,1}, {AS4,1}, {REST,2}, {A4,1}, {REST,1},
  // Bar 3
  {A4,1}, {C5,1}, {REST,1}, {AS4,1}, {A4,1}, {REST,1}, {A4,1}, {G4,1}, {REST,1}, {E4,1}, {G4,3}, {FS4,1}, {REST,1}, {C4,1},
  // Bar 4
  {B3,1}, {REST,1}, {B3,1}, {C4,1}, {REST,2}, {B3,1}, {REST,1}, {B3,1}, {D4,1}, {REST,1}, {C4,1}, {B3,1}, {REST,1}, {B3,1}, {D4,1},
  // Bar 5
  {REST,1}, {G4,1}, {B4,3}, {B4,3}, {A4,1}, {REST,1}, {A4,1}, {AS4,1}, {REST,2}, {A4,1}, {REST,1},
  // Bar 6
  {A4,1}, {C5,1}, {REST,1}, {AS4,1}, {A4,1}, {REST,1}, {A4,1}, {D5,1}, {REST,1}, {C5,1}, {B4,2}, {REST,1}, {B3,1}, {REST,2},
  // Bar 7
  {G4,1}, {REST,1}, {FS4,1}, {G4,1}, {REST,1}, {FS4,1}, {G4,3}, {A4,3}, {G4,1}, {REST,1}, {FS4,1}, {G4,1},
  // Bar 8
  {REST,1}, {B3,1}, {D4,1}, {REST,2}, {D4,1}, {REST,2}, {E4,1}, {REST,2}, {G4,1}, {REST,2}, {FS4,3},
  // Bar 9
  {FS4,1}, {REST,2}, {D4,1}, {REST,2}, {D4,1}, {REST,1}, {FS4,1}, {G4,1}, {REST,1}, {D4,1}, {B3,1}, {REST,2},
  // Bar 10
  {G4,1}, {REST,2}, {AS4,1}, {REST,2}, {A4,3}, {A4,3}, {F4,1}, {REST,1}, {E4,1}, {F4,1},
  // Bar 11
  {REST,1}, {D4,1}, {G4,1}, {REST,2}, {G4,1}, {REST,2}, {G4,1}, {REST,2}, {CS4,1}, {REST,2}, {CS4,3},
  // Bar 12
  {G4,3}, {FS4,1}, {REST,1}, {FS4,1}, {G4,1}, {REST,1}, {GS4,1}, {A4,1}, {REST,1}, {D4,1}, {FS4,1}, {REST,1}, {C4,1},
};
const int tune_harmony_count = sizeof tune_harmony / sizeof *tune_harmony;

// Triangle (bass): Track 1 raised +1 octave so low notes stay audible on the watch speaker.
const TuneNote tune_bass[] = {
  // Bar 1
  {G2,1}, {REST,1}, {G2,1}, {D3,1}, {REST,2}, {G3,1}, {REST,1}, {G3,1}, {D3,1}, {REST,2}, {G2,1}, {REST,1}, {G2,1}, {D3,1},
  // Bar 2
  {REST,1}, {D3,1}, {G3,1}, {G2,1}, {G2,1}, {G3,1}, {REST,1}, {FS3,1}, {F3,1}, {REST,1}, {F3,1}, {C3,1}, {REST,2}, {F3,1}, {REST,1},
  // Bar 3
  {F3,1}, {C4,1}, {REST,2}, {F4,1}, {REST,1}, {F3,1}, {C4,1}, {REST,1}, {C3,1}, {D4,1}, {REST,1}, {D3,1}, {D3,1}, {REST,1}, {D2,1},
  // Bar 4
  {G2,1}, {REST,1}, {G2,1}, {D3,1}, {REST,2}, {G3,1}, {REST,1}, {G3,1}, {D3,1}, {REST,2}, {G2,1}, {REST,1}, {G2,1}, {D3,1},
  // Bar 5
  {REST,1}, {D3,1}, {G3,1}, {G2,1}, {G2,1}, {G3,1}, {REST,1}, {FS3,1}, {F3,1}, {REST,1}, {F3,1}, {C3,1}, {REST,2}, {F3,1}, {REST,1},
  // Bar 6
  {F3,1}, {C4,1}, {REST,2}, {F4,1}, {REST,1}, {F3,1}, {D4,1}, {REST,1}, {D3,1}, {G3,1}, {REST,2}, {G2,1}, {REST,2},
  // Bar 7
  {C4,1}, {REST,2}, {C3,1}, {REST,2}, {C4,1}, {REST,1}, {C3,1}, {D3,1}, {REST,1}, {C3,1}, {B2,1}, {REST,1}, {AS2,1}, {B2,1},
  // Bar 8
  {REST,1}, {D3,1}, {G3,1}, {REST,2}, {B2,1}, {REST,2}, {C4,1}, {REST,1}, {C3,1}, {C3,1}, {REST,2}, {D4,1}, {REST,1},
  // Bar 9
  {D3,1}, {D4,1}, {REST,2}, {G3,1}, {REST,1}, {FS2,1}, {G2,1}, {REST,1}, {A2,1}, {B2,1}, {REST,1}, {D3,1}, {G3,1}, {REST,2},
  // Bar 10
  {C3,1}, {REST,2}, {C4,1}, {REST,2}, {F3,1}, {REST,1}, {F2,1}, {F2,1}, {REST,2}, {AS2,1}, {REST,1}, {A2,1}, {AS2,1},
  // Bar 11
  {REST,2}, {DS3,1}, {REST,1}, {DS2,1}, {DS3,1}, {REST,2}, {A3,1}, {REST,2}, {A2,1}, {REST,2}, {A3,1}, {REST,1},
  // Bar 12
  {A2,1}, {A3,1}, {REST,1}, {A2,1}, {D3,1}, {REST,1}, {D3,1}, {E3,1}, {REST,1}, {F3,1}, {FS3,1}, {REST,1}, {D3,1}, {D4,1}, {REST,2},
};
const int tune_bass_count = sizeof tune_bass / sizeof *tune_bass;

// Track 10 percussion (bars 1-3, repeated TUNE_DRUM_REPEATS times per 12-bar loop).
const TuneNote tune_drums[] = {
  // Bar 1
  {KICK,1}, {REST,1}, {HAT,1}, {SNARE,1}, {HAT,1}, {KICK,1}, {KICK,1}, {REST,1},
  {KICK,1}, {SNARE,1}, {ROLL,1}, {ROLL,1}, {KICK,1}, {HAT,1}, {KICK,1}, {SNARE,1},
  // Bar 2
  {REST,1}, {KICK,1}, {KICK,1}, {REST,1}, {KICK,1}, {SNARE,1}, {ROLL,1}, {ROLL,1},
  {KICK,1}, {REST,1}, {KICK,1}, {SNARE,1}, {HAT,1}, {KICK,1}, {KICK,1}, {HAT,1},
  // Bar 3
  {KICK,1}, {SNARE,1}, {ROLL,1}, {ROLL,1}, {KICK,1}, {HAT,1}, {ROLL,1}, {HAT,1},
  {KICK,1}, {KICK,1}, {HAT,1}, {KICK,1}, {ROLL,1}, {SNARE,1}, {ROLL,1}, {ROLL,1},
};
const int tune_drums_count = sizeof tune_drums / sizeof *tune_drums;
