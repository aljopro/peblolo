# Developing

## Setup

You need a C compiler, Python 3 and the Pebble SDK. These are the versions the
release build uses:

```bash
uv tool install --python 3.12 pebble-tool==5.5.1
```

```bash
pebble sdk install 4.44
```

## Everyday commands

| Command | What it does |
| --- | --- |
| `make test` | Builds and runs the tests on your computer. No SDK needed |
| `make check` | The tests, the tests again with memory checks, and a check that the sprites are current |
| `make build` | Builds `build/peblolo.pbw` |
| `make run` | Builds and installs it in the Time 2 (`emery`) emulator |
| `make sprites` | Regenerates the sprites after art changes |
| `make clean` | Removes build output |
| `pebble logs --emulator emery` | Shows the app's log output |

In the emulator, click and hold the screen to act as a finger, and use the arrow
keys as the watch buttons. The emulator releases a held key after a quarter of a
second, so walking with a key can stutter. A real watch doesn't.

## Code layout

| Path | Contents |
| --- | --- |
| `src/c/game.c`, `game.h` | The rules: movement, monsters, shots, tools |
| `src/c/play.c`, `play.h` | Screens, input, tries and records |
| `src/c/rooms.c` | The 15 rooms and their hints |
| `src/c/art.c` | Drawing the rooms and title |
| `src/c/main.c` | The watch app: menus, buttons, touch, timer, storage |
| `src/c/tune.c`, `music.c` | Music data and speaker playback |
| `art/*.json` | Pixel art as text grids |
| `tools/` | Sprite generator and art preview |
| `tests/` | Host tests and a solution route for every room |

`game.c`, `play.c`, `rooms.c` and `tune.c` don't use the Pebble SDK, so the tests
run them directly. Keep new rules in those files.

The game runs at 20 ticks a second (`HZ`). Positions are counted in half tiles,
so anything one tile wide is 2 units wide.

## Adding or changing a room

A room in `src/c/rooms.c` has a name, a hint, eleven rows of eleven characters,
and optional tools.

| Character | Meaning |
| --- | --- |
| `.` | Floor |
| `#` `R` `T` | Wall, rock, tree |
| `~` | Still water |
| `u` `r` `d` `l` | River current going up, right, down, left |
| `!` `:` `+` | Lava, sand, grass |
| `^` `>` `v` `<` | Arrows |
| `c` `k` | Cracked bridge with two crossings left, or one |
| `@` | Start |
| `o` `*` | Heart, magic heart |
| `V` `E` | Chest, exit stairs |
| `B` `P` | Emerald block, pad |
| `K` `S` | Snakey, fire-breather |
| `H` `D` | Patroller, sideways or up and down |
| `C` `M` `L` `Y` | Roller, skull, Leeper, Rocky |
| `G` `W` `Z` | Medusa, Don Medusa going sideways, Don Medusa going up and down |

A room needs exactly one start, chest and exit, at least one heart, and no more
pads than blocks. It can hold up to 12 monsters and 12 blocks, and a tool can't
ask for more hearts than the room has.

To give a tool, set how many hearts earn it, for example
`.grant = {[HAMMER]=1, [BRIDGE]=2}`.

Every room needs a route in `tests/routes.h`, in the same order as the rooms.
`make test` plays each route and fails if it doesn't reach the exit. The letters
are explained at the top of that file.

Add new rooms at the end. Saved progress and scores refer to rooms by their
position, so inserting or reordering rooms shifts players' results. The game has
space for 32 rooms (`ROOM_SLOTS`).

## Art

Sprites are text grids in `art/`, limited to the watch's 64 colors and 15 colors
per sprite. After editing them, run `make sprites` and commit
`src/c/sprites_data.h` with the art. `make check` fails if you forget.

`tools/preview_art.py` draws review sheets into `art/previews/` and needs Pillow.
Its mock-up screens are older than the game, so check the emulator for the real
look.

## Music

`src/c/tune.c` holds the notes and `src/c/music.c` sets how loud each voice is.
The voices are added together, so raising them too far makes static. Leave the
speaker volume at 100 and adjust the individual voices instead.

## Saved data

| Storage key | Contents |
| --- | --- |
| 1 | Unlocked room and whether the campaign is finished |
| 2 | Music off |
| 3 | Try counts for rooms not yet cleared |
| 100 + room | That room's records |

Old saves must keep loading. Only add fields to the end of `RoomRecord`.

## Pull requests and releases

Changes reach `main` through pull requests with a green build. The workflow and
the release steps are in [Contributing](../CONTRIBUTING.md).
