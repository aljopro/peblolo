# Peblolo

A real-time block-and-egg puzzle game for Pebble Time 2.

<p>
  <img src="docs/images/title.png" width="200" alt="Title screen">
  <img src="docs/images/raft.png" width="200" alt="Riding an egg across a river">
  <img src="docs/images/fireball.png" width="200" alt="A fireball flying toward Peblolo">
  <img src="docs/images/room.png" width="200" alt="A room with hearts, water and monsters">
</p>

Collect every heart, open the chest and climb the stairs out. Along the way you
push blocks, lay bridges, smash rocks, turn arrows, and shoot monsters into eggs
you can shove aside or ride across water.

- 15 rooms, unlocked one at a time
- Touch and button controls
- No game over: each room counts your tries
- Best time, steps and tries for every room
- A looping chiptune you can switch off

## Controls in a room

| Do this | To |
| --- | --- |
| Swipe | Face that way |
| Tap | Move half a square |
| Touch and hold | Walk until you lift your finger |
| Select | Walk the way you face |
| Up | Use the tool in hand |
| Up, twice quickly | Switch tools |
| Down | Turn right (hold to keep turning) |
| Back | Pause |

The full rules are in [How to play](docs/HOW-TO-PLAY.md).

## Install

You need a Pebble Time 2.

1. On your phone, download `peblolo.pbw` from the
   [latest release](https://github.com/aljopro/peblolo/releases/latest).
2. Open it with the Pebble app while your watch is connected.

Releases up to 1.4.0 have older controls than the ones described here. To get
the current game, [build it yourself](docs/DEVELOPING.md).

## Build

With the Pebble SDK installed:

```bash
make test
```

```bash
make run
```

`make run` builds the game and starts it in the emulator. Setup, the code layout
and how to add rooms are in [Developing](docs/DEVELOPING.md).

## More

- [How to play](docs/HOW-TO-PLAY.md)
- [Developing](docs/DEVELOPING.md)
- [Contributing and releasing](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md)

The code is under the MIT license. See [LICENSE](LICENSE).
