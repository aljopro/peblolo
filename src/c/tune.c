#include "tune.h"

enum {
  REST = 0,
  B2 = 47, C3 = 48, D3 = 50, E3 = 52, FS3 = 54, G3 = 55, A3 = 57, B3 = 59, D4 = 62,
  G4 = 67, A4 = 69, B4 = 71,
  C5 = 72, CS5 = 73, D5 = 74, E5 = 76, FS5 = 78, G5 = 79, GS5 = 80, A5 = 81, B5 = 83
};

// One line per bar, four beats a line; each adds up to 12 ticks.
const TuneNote tune_melody[] = {
  {B4,2},{D5,1},   {G5,1},{REST,1},{G5,1},   {FS5,2},{E5,1},  {D5,2},{REST,1},
  {E5,2},{G5,1},   {B5,1},{REST,1},{B5,1},   {A5,2},{G5,1},   {E5,2},{REST,1},
  {C5,2},{E5,1},   {G5,2},{E5,1},            {D5,2},{FS5,1},  {A5,2},{FS5,1},
  {G5,2},{D5,1},   {B4,2},{D5,1},            {A4,3},          {REST,2},{D5,1},

  {B4,2},{D5,1},   {G5,1},{REST,1},{G5,1},   {FS5,2},{E5,1},  {D5,2},{REST,1},
  {E5,2},{G5,1},   {B5,1},{REST,1},{B5,1},   {A5,2},{G5,1},   {E5,2},{REST,1},
  {C5,2},{E5,1},   {A5,2},{G5,1},            {FS5,2},{E5,1},  {FS5,2},{A5,1},
  {G5,2},{REST,1}, {D5,2},{REST,1},          {G5,3},          {REST,3},

  {E5,1},{REST,1},{E5,1},  {G5,2},{E5,1},    {C5,2},{D5,1},   {E5,3},
  {D5,1},{REST,1},{D5,1},  {G5,2},{D5,1},    {B4,2},{C5,1},   {D5,3},
  {CS5,1},{REST,1},{CS5,1},{E5,2},{CS5,1},   {A4,2},{CS5,1},  {E5,2},{G5,1},
  {FS5,3},                 {A5,3},           {D5,2},{E5,1},   {FS5,2},{REST,1},

  {G5,2},{E5,1},   {C5,2},{E5,1},            {G5,2},{A5,1},   {G5,2},{REST,1},
  {FS5,2},{D5,1},  {B4,2},{D5,1},            {GS5,2},{E5,1},  {B4,2},{E5,1},
  {A5,2},{E5,1},   {C5,2},{E5,1},            {FS5,2},{D5,1},  {A4,2},{C5,1},
  {B4,2},{D5,1},   {G5,2},{REST,1},          {A5,2},{REST,1}, {FS5,2},{REST,1},
};
const int tune_melody_count = sizeof tune_melody / sizeof *tune_melody;

// Two entries (half bars) per bar. The octave hop keeps the low notes audible.
const TuneBass tune_bass[] = {
  {G3, D4}, {G3, D4},
  {E3, B3}, {E3, B3},
  {C3, G3}, {D3, A3},
  {G3, D4}, {D3, A3},

  {G3, D4}, {G3, D4},
  {E3, B3}, {E3, B3},
  {C3, G3}, {D3, A3},
  {G3, D4}, {G3, D4},

  {C3, G3}, {C3, G3},
  {G3, D4}, {G3, D4},
  {A3, E3}, {A3, E3},
  {D3, A3}, {D3, A3},

  {C3, G3}, {C3, G3},
  {B2, FS3}, {E3, B3},
  {A3, E3}, {D3, A3},
  {G3, D4}, {D3, A3},
};
const int tune_bass_count = sizeof tune_bass / sizeof *tune_bass;
