# 1945

A vertical scrolling shoot 'em up written in C11 with [raylib]
## How to play

Download `1945-v1.0.0-windows.zip` from the **Releases** page, extract it and run
`1945.exe`. Keep `raylib.dll` and the `assets` folder next to the executable.

### Controls

| Action | Keyboard | Gamepad |
|---|---|---|
| Move | Arrow keys or `W` `A` `S` `D` | Left stick / D-pad |
| Shoot (hold) | `SPACE`, `J` or `Z` | `A` / right trigger |
| Pause | `P` or `ESC` | `START` |
| Menu | Up / down + `ENTER` | D-pad + `A` |
| Music on/off | `M` | |

### Rules

- You start with 3 lives and 100 energy. An enemy bullet costs 20 energy,
  crashing into an enemy 40, crashing into the boss 100.
- When energy runs out you lose a life and one weapon level. The plane comes back
  blinking: for 3 seconds you cannot control it and it cannot be hit.
- Your bullets can destroy enemy bullets (+10 points).
- The game ends when you run out of lives. The 5 best scores are saved.

### Enemies

| Enemy | Hits | Points | Behaviour |
|---|:---:|:---:|---|
| Green (Scout) | 1 | 100 | Flies straight, never shoots |
| Orange (Raider) | 1 | 150 | Usually crosses the screen diagonally, aims at you |
| Grey (Weaver) | 2 | 200 | Zigzags and shoots |
| Blue (Gunner) | 5 | 400 | Stops and fires 3 bullets at a time |

The boss shows up after about one minute, then again after every 75 seconds of
enemy waves, with more health each time. Below half health it attacks faster.

### Power-ups

| Icon | Effect |
|---|---|
| Green POW | Double shot, then triple shot |
| Orange POW | +50 energy |
| Plane | +1 life (up to 5) |

## Developer guide

### Build

You need Windows 64-bit and Visual Studio 2022 with the *Desktop development with
C++* workload, which includes CMake. All libraries are already in `libs/`.

Open the folder in Visual Studio, select `1945.exe` as startup item and press F5.
Or use CMake (3.20 or newer) from the *Developer PowerShell for VS 2022*:

```powershell
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

The executable is created in `build/bin/<config>/`.

### Project structure

```
assets/                  images and sounds
game/include, game/src   game code
libs/aiv-collections/    vector, linked list, dictionary
libs/clove-unit/         unit test framework
libs/raylib/             prebuilt raylib 6.2
tests/src/               unit tests
```

The code is split into two targets:

- **`game_core`**, a static library with the game logic. It only uses raylib types
  and calls no raylib functions, so the tests run without opening a window.
- **`1945.exe`**, which handles window, input, rendering, audio and menus.

| Module | Purpose |
|---|---|
| `config.h` | Game constants: speeds, damage, lives, pool sizes |
| `entities.h` | Structs for player, enemies, bullets, power-ups and boss |
| `world` | Game rules: shooting, collisions, score, game over |
| `level` | Scrolling background, random islands, enemy waves |
| `player`, `enemy`, `boss` | Movement and state of each entity |
| `pool` | Fixed-size object pool |
| `collision`, `anim`, `rng`, `highscore` | Helpers used by the modules above |
| `main` | Main loop and screen state machine |
| `assets` | Packs all images into one texture atlas at startup |
| `input`, `render`, `audio`, `screens` | Input, drawing, sound and menus |

Each frame `main` reads the input, calls `world_update()`, plays the sounds for the
events set in `world.events`, then draws the world.

### Collections

- `aiv_vector`: object pools, high scores, atlas packing
- `aiv_list`: queue of enemies waiting to spawn
- `aiv_dictionary`: sprites by name

### Memory

Every module that allocates memory has a matching function to free it, such as
`world_init` / `world_destroy` and `assets_load` / `assets_unload`. Run the Debug
build from Visual Studio (F5): leaks are listed in the Output window on exit.

### Adding content

- **Balance**: edit `config.h`.
- **Enemy**: add a value to `enemy_type_t`, a row to `ENEMY_INFO` in `enemy.c`, and
  its sprite and rotation in `ENEMY_SPRITES` and `ENEMY_BASE_ROTATION` in `render.c`.
- **Formation**: add a value to `formation_t` and a `case` in `generate_wave()`, and
  unlock it in `unlocked_formations()`, all in `level.c`.
- **Image**: add a row to `SPRITE_FILES` in `assets.c`, then get it with `assets_sprite()`.

### Conventions

- `snake_case` names, module name as function prefix, `_t` suffix for types.
- `position` is always the centre of the sprite.
- Speeds are in pixels per second and multiplied by `dt`.

### Credits

Art from Ari Feldman's SpriteLib, provided with the assignment. Libraries: raylib
(zlib licence) and clove-unit (MIT licence).
