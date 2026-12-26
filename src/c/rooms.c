#include "game.h"

const Room rooms[] = {
  {
    .name = "Tideglass Bay",
    .hint = "Collect all three hearts. Claim the open chest, then leave by the exit door.",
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
    .hint = "Push the emerald block onto the relay pad to unlock the chest.",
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
    .hint = "Tap to turn the dragon into an egg. Push east and keep walking to raft.",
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
    .hint = "Turn the arrow clockwise. The skull wakes on the last heart. Grass blocks pursuit.",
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
    .hint = "Bridge the lava at the narrow neck. Watch the patroller on the far side.",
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
    .hint = "Push each emerald block north twice. Loop below to reach the second one.",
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
    .hint = "Trees let shots through. Fire twice to clear the lane before the dragon returns.",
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
    .hint = "Two powers, one heart. Down cycles. Hammer the rock first, then bridge the lava.",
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
    .hint = "Keep the roller behind grass. Line up the relay before waking the skull.",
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
    .hint = "Power the pad, turn the arrow, then raft the egg dragon into the water.",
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
  },
  {
    .name = "Snail & Gorgon",
    .hint = "Egg Snakey and push it east to shield Medusa's swords. Cross the cracked bridge.",
    .rows = {
      "###########",
      "#~~~~.~~~~#",
      "#~~~...~~~#",
      "#..#...#VE#",
      "#..#...#c.#",
      "#..#.o.#.~#",
      "#@*.K...o.#",
      "#...###...#",
      "#....G....#",
      "#...~~~...#",
      "###########"
    }
  },
  {
    .name = "Current Drift",
    .hint = "Egg Snakey and push east into the river current. Ride the drift to the far heart.",
    .rows = {
      "###########",
      "#~~~~~~~~~#",
      "#~~~~~~~VE#",
      "#~~~~~~~c~#",
      "#~~~~~~~.o#",
      "#@*.Krrr..#",
      "#~~~~~~~.o#",
      "#~~~~~~~~~#",
      "#~~~~~~~~~#",
      "#~~~~~~~~~#",
      "###########"
    }
  },
  {
    .name = "Hall of Blades",
    .hint = "Touch Leeper to lull it asleep. Dodge Rocky and Don Medusa's flying swords.",
    .rows = {
      "###########",
      "#..#W..#VE#",
      "#..#...#..#",
      "#..#..B#c.#",
      "#@.....#..#",
      "#...L..#..#",
      "#...o..#..#",
      "#...##.#..#",
      "#...#.o.Y.#",
      "#...#.....#",
      "###########"
    }
  }
};

const int room_count = sizeof rooms / sizeof rooms[0];
