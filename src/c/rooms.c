#include "game.h"

const Room rooms[] = {
  {
    .name = "Tideglass Bay",
    .hint = "Find all three stars. Touch the bright beacon, then the open gate.",
    .rows = {
      "###########",
      "#~~..TT...#",
      "#~.+..T.+.#",
      "#..o...+V.#",
      "#.T..RR...#",
      "#..+T~~T..#",
      "#.....+o..#",
      "#TT..T....#",
      "#.@.o...E.#",
      "#..+..~~~.#",
      "###########"
    }
  },
  {
    .name = "Mosslight Steps",
    .hint = "Face the river from dry land. Press Up to lay a short-lived bridge.",
    .rows = {
      "###########",
      "#..+T....T#",
      "#.@....o..#",
      "#..TRR..+.#",
      "#~~~~~~~~~#",
      "#~..TT..~~#",
      "#..T...+..#",
      "#.R....oT.#",
      "#..V....E.#",
      "#T..+++..T#",
      "###########"
    }, .grant = {[BRIDGE]=1}
  },
  {
    .name = "Saffron Dunes",
    .hint = "Sand slows you down. Stand squarely below the rock and use the hammer.",
    .rows = {
      "###########",
      "#!!...T.E.#",
      "#!!T..R..+#",
      "#..:.o..V.#",
      "#.+::::.TT#",
      "#####R#####",
      "#..::::..+#",
      "#T..:o:.TT#",
      "#.@...:...#",
      "#..+TR..!!#",
      "###########"
    }, .grant = {[HAMMER]=1}
  },
  {
    .name = "Relay in Rain",
    .hint = "Park the crate exactly on the relay. Leave it there to power the beacon.",
    .rows = {
      "###########",
      "#~..+...~~#",
      "#~.o...o.~#",
      "#...T#T...#",
      "#.#..~..#.#",
      "#.@B.P....#",
      "#TT.#~#.+T#",
      "#...+T..T.#",
      "#E.....V..#",
      "#..TT..+..#",
      "###########"
    }
  },
  {
    .name = "Shellshore",
    .hint = "Tap to turn the guard into a shell. Push east and keep walking to sail.",
    .rows = {
      "###########",
      "#..T~~~.T.#",
      "#T..+~~...#",
      "#..TT~~.V.#",
      "#.+.#~~T..#",
      "#.*.S~~.o+#",
      "#.@T#~~...#",
      "#T...~~T.+#",
      "#..+~~~.E.#",
      "#~~~~~~..T#",
      "###########"
    }
  },
  {
    .name = "Lantern Loom",
    .hint = "Turn the gate clockwise. The hunter wakes on the last star. Flowers block pursuit.",
    .rows = {
      "###########",
      "#T..#..+..#",
      "#.+.#.M.T.#",
      "#..T#...T.#",
      "#T..#.+...#",
      "#.@o<.+..T#",
      "#..T#.+TT.#",
      "#.+.#.+...#",
      "#T..#.o.V.#",
      "#...#T..E.#",
      "###########"
    }, .grant = {[TURN]=1}
  },
  {
    .name = "Galehook Reach",
    .hint = "Cross the fire at the narrow neck. Watch the tide patrol on the far side.",
    .rows = {
      "###########",
      "#....!!..T#",
      "#.@T.!!..D#",
      "#..T.!!.#.#",
      "#..o.!..#.#",
      "#T.##!!...#",
      "#..T.!!+T.#",
      "#....!!...#",
      "#TT..!!oVE#",
      "#..+T!!..T#",
      "###########"
    }, .grant = {[BRIDGE]=1}
  },
  {
    .name = "Twin Moons",
    .hint = "Push each crate north twice. Use the path below to reach the second one.",
    .rows = {
      "###########",
      "#~~~T.T~~~#",
      "#...+E...V#",
      "#..P.T.P..#",
      "#T..###.o.#",
      "#..B.~.B.T#",
      "#.+..o..+.#",
      "#T.@.#..T.#",
      "#..T.~~...#",
      "#~~~.~~..T#",
      "###########"
    }
  },
  {
    .name = "Pine Curtain",
    .hint = "Trees let bolts through. Fire twice to clear the lane before the guard returns.",
    .rows = {
      "###########",
      "#~...T...E#",
      "#~.####.#V#",
      "#..>....So#",
      "###.#T#T###",
      "#..*.T#...#",
      "#.T..#..T.#",
      "#.@.+#H...#",
      "#...T#..+.#",
      "#TT..#..~~#",
      "###########"
    }
  },
  {
    .name = "Cinder Locks",
    .hint = "Two tools, one star. Down swaps tools. Break the rock first, then span the lava.",
    .rows = {
      "###########",
      "#T..!.T.E.#",
      "#...!..+..#",
      "#T#T!##.###",
      "#...!...o.#",
      "#...!..TT.#",
      "###@#.....#",
      "#..oR!....#",
      "#TT##!.TT.#",
      "#..T!...V.#",
      "###########"
    }, .grant = {[BRIDGE]=1, [HAMMER]=1}
  },
  {
    .name = "Glass Garden",
    .hint = "Keep the crawler behind flowers. Line up the relay before waking the hunter.",
    .rows = {
      "###########",
      "#~.C.TT.E.#",
      "#~...+...V#",
      "#T+++###..#",
      "#..o.#~#o.#",
      "#.TP.#~#..#",
      "#..B...+..#",
      "#.@..T.TM.#",
      "#.+..T..T.#",
      "#TT..~...+#",
      "###########"
    }
  },
  {
    .name = "Beacon Crown",
    .hint = "Power the pad, turn the gate, then send the guard sailing into the strait.",
    .rows = {
      "###########",
      "#...#~~..E#",
      "#.T.#~~.V.#",
      "#...#~~.o.#",
      "#T.##~~T..#",
      "#.*<M~~..+#",
      "#..##~~.T.#",
      "#..P#~~...#",
      "#..B#~~T.M#",
      "#.@.#~~...#",
      "###########"
    }, .grant = {[TURN]=1}
  }
};

const int room_count = sizeof rooms / sizeof rooms[0];
