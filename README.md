# U.N. Squadron Recomp

A native recompilation of **U.N. Squadron** (USA), built on
[snesrecomp](https://github.com/RetroPortingToolKit/snesrecomp).

A side-scrolling shooter by Capcom, running as a native program.



> **You must legally own a copy of the game.** No ROM data is distributed with
> this project, in the repository or in any release. The recompiled C is
> generated locally from your own copy and is never committed.

## AI disclosure

What this project adds was written with Claude, an AI model from Anthropic, under the maintainer's supervision.

## Status

**Build 7, 2026-12-30 (Steam Deck, Windows and Android).** In normal play the same as build 5, whose first 70 seconds it
repeats exactly in picture and sound; the changes are in the controls. The following was checked with build 5. The game was played by script on Ubuntu from power-on
to the credits: all nine missions of one route, with the shop, briefings, result screens, ending and staff roll, and no
missing-code errors. Missions 5 to 9 were run with God mode on. The first part was also run on Windows.

- **Mesen**, missions 1 to 4 on the same buttons: the same picture at 654 of 654 points, and the same lives, health,
  kills, plane position and boss health at 125 of 125 points.
- **Mesen**, missions 5 to 9 up to the last boss, on the same buttons with God mode on: the same picture at 722 of 722
  points (709 dot for dot, 13 by one shade of colour). The last boss, the ending and the credits were played separately
  in this build and are not compared with Mesen.
- **Snes9x** puts the enemy units on the target map in other places and drifts apart in mission 9; Mesen agrees with this
  build in both.
- The submarine and convoy targets were played on Snes9x only.
- Save states were loaded and played on: memory stays the same as without them.

**Controllers:** checked with a pretend controller, not a real one ([tests/pad](tests/pad)): all twelve buttons, changing
them in the settings (kept after a restart), the dead zone, unplugging, and two controllers at once.

**Android:** an app for Android 7 or later on 64-bit ARM, with touch buttons and controller
support; it asks for your own ROM, as it is or in a zip. It builds and its contents were checked, but it has **not been run on a real Android
device**, and its speed on a phone is unknown. How to build it: [docs/BUILD.md](docs/BUILD.md).

**Settings menu:** Select + L3, Select + Start held for a second, Esc or Insert. **Reduced flashing** is on its
ACCESSIBILITY page and off by default. In the first mission
it softens the red flash when the plane is hit and the yellow flashes of the boss;
fades, menus and scene changes look the same. The strongest flashing found is the battleship of mission 4: 8 flashes a
second with the option off, 2 on Standard, 1 on Maximum. The smaller yellow blinks of the mission 6, 8 and 9 bosses
are only softened. It is no guarantee for people with
photosensitive epilepsy, and small flashes stay.

**God mode**, for quick test runs, is on the GAME OPTIONS page and off by default: nothing can
hit the plane. It changes nothing in the ROM; see `src/god_mode.c`.

**Rewind** goes back to exactly the chosen moment: from there the whole work memory was the same as the first time on every
frame compared (three tests, up to 354 frames back). **Sound** in 40-second pieces of missions 3 to 9, three
bosses among them, matches Snes9x in tone and loudness.

**The other two pilots** were each played through the first mission and the shop after it, with God mode on: the same
picture as Mesen at 275 of 275 points for each. **Sleep and wake** (the Linux program stopped for 20 seconds and woken):
it goes on at its usual speed, with sound. What to try on a real device: [docs/TESTING.md](docs/TESTING.md).

Not checked yet: a real Steam Deck, the start window and a real controller.
These builds run all game code in the framework's interpreter, so they hold no
code made from the game. How they are built: [docs/BUILD.md](docs/BUILD.md).

## ROM identity

| | |
|---|---|
| File | `U.N. Squadron (USA).sfc` |
| Publisher | — |
| Developer | — |
| Year | — |
| Mapping | lorom |
| Region | USA (North America) |
| Coprocessor | none |
| CRC32 | `231f0f67` |
| SHA-256 | `0b155a54b6134601fc0791252a63ca73efd522667c3d6fd7a44f5b3c500039d7` |

`tools/regen.sh` refuses to run against anything else, so a mismatched
revision fails immediately instead of producing subtly wrong output.

## Build

```sh
git submodule update --init --recursive
bash tools/regen.sh --rom /path/to/U.N. Squadron (USA).sfc
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

On Linux without the XTEST development package, add `-DSDL_X11_XTEST=OFF` to
the first `cmake` command. Use the default SDL3: at the pinned version the
launcher's SDL2 code does not compile.

The ROM does not have to live in the repository — keeping it on your own
drive is the better habit, and `SNESRECOMP_ROM` sets the path once for a
shell. Without either, `tools/regen.sh` finds `U.N. Squadron (USA).sfc` at the repo root,
then the path the setup wizard recorded in `rom.cfg`; `.gitignore` blocks
both from ever being committed.

`tools/regen.sh` verifies the ROM, generates `src/gen/*.c`, and re-syncs
`recomp/funcs.h`. Re-run it whenever you change anything under `recomp/`.

## Run

```sh
./build/UNSquadronSNESRecomp                     # launcher picks the ROM
./build/UNSquadronSNESRecomp /path/to/U.N. Squadron (USA).sfc # or name it and skip the launcher
```

With no ROM on the command line the build opens the recomp-ui launcher: a ROM
picker with a verification badge, plus display / audio / input settings. Your
choice is cached in `rom.cfg` beside the executable, so the next launch opens
on it and "Skip launcher on boot" makes it immediate. If the launcher is not
built in (`--no-recomp-ui`), the host falls back to a native file picker.

Either way the ROM is checked against the digests above before anything boots
— a dump that could not have produced this build is refused at the door rather
than mis-executing ten frames in.

## Layout

| Path | What lives there |
|---|---|
| `recomp/` | Analysis input: `bank*.cfg`, `symbols.toml`, generated `funcs.h` |
| `rom_identity.txt` | ROM digests — read by the build, `tools/regen.sh` and CI |
| `src/` | Host code you own: `main.c`, `game_rtl.c` |
| `src/gen/` | Generated C. Never committed — regenerate locally |
| `snesrecomp/` | Framework submodule (owns `lib/recomp-net`, `lib/retcomm-rbengine`) |
| `tools/` | `regen.sh` — the ROM → C pipeline |
| `scripts/` | `package_release.sh` — player-facing zip |
| `framework_pins.txt` | Exact framework commits this project was scaffolded against |

## Porting from here

The scaffold stops where the game-specific work starts. In rough order:

1. **Make it boot.** `src/game_rtl.c` holds the frame driver. It starts on
   the framework's beam-aligned driver (`snesrecomp/runner/src/beam_frame_driver.h`):
   one frame per PPU field, interrupts taken where the beam latches them,
   the field rasterized from the raster journal. A title whose main loop it
   does not fit replaces those calls with its own driver.
2. **Name things.** Add entries to `recomp/symbols.toml` as you identify
   routines, then re-run `tools/regen.sh`. Set `emit = true` to promote one
   into ahead-of-time analysis; leave it false to keep it interpreted.
   Regen synchronizes the marked blocks in each bank cfg, creating missing
   configs. Only proven variants become AOT code. See `recomp/README.md`.
3. **Resolve dispatch misses.** After every run, deal with unresolved
   indirect targets before anything else — they are the reason a port
   diverges, and they are cheap to fix early.
4. **Never synthesise a result** to get past uncovered code, and never edit
   `src/gen/` by hand. Fix the config or the framework and regenerate.

## Multiplayer

Single player.

## Credits

- [snesrecomp](https://github.com/RetroPortingToolKit/snesrecomp) and
  [recomp-ui](https://github.com/mstan/recomp-ui) by their authors: the
  recompiler, the SNES runtime, the launcher and this project's template.
- The settings menu (`src/quintet_menu.*`), its hooks in the engine patch, the
  flicker detector (`src/flash_flicker.h`) and the Steam Deck library fix come from the Quintet Enhanced Recomp project. The menu
  grew out of Soul Blazer's `sb_menu.c` by NineKain. PolyForm Noncommercial 1.0.0.
- What this project adds to them was built with Claude, from Anthropic, under
  the maintainer's supervision.
- U.N. Squadron belongs to its rights holders. No claim is made over the game.

## License

This project's own source is under the license in `LICENSE`. The framework
carries its own terms — see `snesrecomp/LICENSE` and
`snesrecomp/THIRD_PARTY_ATTRIBUTION.md`. Neither covers the game data, which
is not distributed here.

Code by others that is quoted or followed here, with its notices: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
