# so_long

A small 2D game in C: collect the safe crystals, avoid the trapped ones, and reach
the golden exit. It runs natively with MiniLibX and in the browser with
WebAssembly.

**[Play it in your browser](https://dansylvaincom.vercel.app/demos/so-long/)**

## Background

so_long started as a [42](https://42.fr/) school project, which I wrote with
MiniLibX: one kind of collectible, then an exit. I had gathered sprites for
several crystal types and explosions, and planned trapped collectibles, but ran
out of time.

I later extended the game with AI assistance (Claude Code): the traps, health
points, random maps, a game core shared by two front ends, and the WebAssembly
version.

## Rules

- Collect every safe crystal. The golden exit then appears: step on it to win.
- There are four crystal types. In each game, one type is trapped (two in hard
  mode), and you do not know which.
- Stepping on a trapped crystal costs one of your three health points. The crystal
  explodes and its type is revealed.
- Traps are placed so that every safe crystal and the exit can be reached without
  stepping on one. Very narrow maps may get fewer traps, or none.

## Build

Developed on Linux (WSL2). On Debian or Ubuntu:

```sh
sudo apt-get install build-essential libx11-dev libxext-dev zlib1g-dev
git clone https://github.com/dansylvain/so_long_Wasm.git
cd so_long_Wasm
make
```

## Play

Run the game from the project folder, since sprites are loaded from `assets/`.

```sh
./so_long maps/map1.ber               # play a map file
./so_long --random                    # random 15 x 11 map
./so_long --random --size 11x9 --hard # smaller map, two trapped types
./so_long --random --seed 7           # replay a given game
```

| Option       | Effect                                                    |
| ------------ | --------------------------------------------------------- |
| `--random`   | Generates a map instead of reading a file                 |
| `--size WxH` | Size of a random map, from 5 to 64 per side, walls included |
| `--hard`     | Two trapped crystal types instead of one                  |
| `--seed N`   | Fixes the random draw; the seed is printed at start       |

| Key        | Action                              |
| ---------- | ----------------------------------- |
| Arrow keys | Move; hold to keep moving           |
| `R`        | Replay the same game                |
| `N`        | Next game (next seed)               |
| `Esc`      | Quit                                |

The move count is also printed in the terminal. An explosion stops a held move:
press a key again to continue.

## Map format

A `.ber` file describes a rectangle, one character per cell:

| Character | Cell         |
| --------- | ------------ |
| `1`       | Wall         |
| `0`       | Floor        |
| `C`       | Crystal      |
| `E`       | Exit         |
| `P`       | Player start |

```text
11111111
1P0C0C01
10110101
1C0000E1
11111111
```

A map is accepted if it is closed by walls, has exactly one `P`, one `E` and at
least one `C`, every crystal and the exit can be reached, and it is at most 64 by
64. Otherwise the game prints `Error` and the reason. Crystal types and traps are
drawn from the seed.

## Code layout

| Path         | Content                                                |
| ------------ | ------------------------------------------------------ |
| `core/`      | Rules, map validation, map generation, trap placement  |
| `src/`       | MiniLibX front end: window, rendering, keyboard        |
| `tests/`     | Tests of the core                                      |
| `assets/`    | XPM sprites                                            |
| `libft/`, `ft_printf/` | My C libraries from earlier 42 projects      |
| `mlx_linux/` | MiniLibX                                               |

The core has no graphics, no file access and no allocation, so the same code
serves the native game and the browser. It uses its own random generator: a seed
gives the same map on both.

## Tests

```sh
make test
```

Builds the core with AddressSanitizer and UndefinedBehaviorSanitizer, then checks
map validation and game rules, and plays thousands of generated maps to completion
without stepping on a trap.

## Web version

The web page compiles a copy of `core/` with Emscripten and draws the game on a
canvas with TypeScript. Its sources are in the website repository:
[`wasm/so-long`](https://github.com/dansylvain/dansylvain.com/tree/main/wasm/so-long).
