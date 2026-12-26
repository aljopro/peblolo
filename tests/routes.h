#pragma once

// Uppercase directions walk a full tile. Lowercase turns in place.
// A uses a tool, X selects the next, F fires, . advances one simulation tick.
static const char *const routes[] = {
  "RRRRRUULLLLUUURRRRRDDDDD",
  "RRRRRDADDDDLLLLDRRRRR",
  "RRRUUAUUURRRUU",
  "RRLUUURRRRDDDDDDLLLLLL",
  "UrF.....RRRRRRUUDDDDD",
  "RARRRDDDRRD",
  "DDRRARRRDDDDRR",
  "UUUDDRRRRUURRUULLLL",
  "RUUUUrFF............RRRRRRUU",
  "DrXARARRRRRUUULRDDDDDLRUUUUULLUUUR",
  "RURUULRDDRRRRUUUURLU",
  "RULUUUrAF...RRRRRRUUUUR",
  "RFRRURRDRRUUUR",
  "RF...RRR.........................................RRDUULUUR",
  "DDRRRRRDDDRRRUUUUUUULUR"
};
