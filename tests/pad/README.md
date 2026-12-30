Controller test, without a window: a pretend SDL3 gamepad works the game and its settings menu in three starts
(95 checks: all buttons, changing them, saved after a restart, dead zone, unplug and plug, two controllers).

`rewind_A` to `rewind_D` are button scripts for the rewind strip (`--load-state` a moment in a mission first): with
`PAD_HASH=FILE` every frame's work memory is written as one number, and after `mark back` the numbers must repeat those of
the moment gone back to. Run with `rewind_C` (cancel), they must not.

Test build only: in `src/main.c` include `pad_test.inc` after `kMenuGame`, call `PtTick()` in `MenuFrame` and set
`.menu_panel = PtPanel`. Then `python3 mk.py` writes the button scripts and the expected answers, and `run.sh EXE` plays
and checks them. Paths in the files are the maintainer's (`~/uns-roms`); the ROM is not included.
