# U.N. Squadron — PlayStation Vita bring-up (recipe + status)

> Phase 0 of the Vita-native port initiative. Goal: a bootable `.vpk` of
> U.N. Squadron built from the snesrecomp Vita host path, and a reusable recipe
> for the other SNES recomp titles (Quintet x3, ActRaiser 2).
>
> All code in this project was built with Claude, from Anthropic, under the
> maintainer's supervision. The snesrecomp framework and its Vita host are
> third-party (see **Credits & licences** at the bottom); only the U.N. Squadron
> port glue and this recipe are ours.

---

## 0. The situation in one paragraph (read this first)

The initiative brief assumed "snesrecomp already carries a REAL Vita host." That
is true **only for the `mrOt4/babel-recomp` fork** (used by Quintet's *Illusion of
Gaia*). It is **not** true for the upstream `mstan/snesrecomp` that U.N. Squadron
is pinned to (`eab7bcb`), which is a **desktop + Android** framework with **no
console/Vita support at all**. So a Vita build of U.N. Squadron requires
**transplanting** the Vita host onto its framework — a real (but moderate) port,
not just "building an existing host." Two more facts size the work: **VitaSDK is
not installed on this box**, and **no `.vpk` has ever been built on this machine** —
the Vita host is real *source* but has never been built end-to-end.

| | repo / commit | Vita host? |
|---|---|---|
| U.N. Squadron framework (submodule) | `mstan/snesrecomp` @ `eab7bcb` | **NO** |
| Vita-capable fork | `mrOt4/babel-recomp` @ `e6c5f9b` ("wip") | **YES** (full Switch/3DS/Vita/Android) |

We cannot simply repoint U.N. Squadron's submodule to babel-recomp: U.N. Squadron's
recompiled `src/gen` + glue include framework headers (`beam_frame_driver.h`,
`program_module.h`, `program_sources.h`) that **do not exist** in the older
babel base — it would not build. The codegen host ABI (`snesrecomp_codegen_host.h`)
*is* byte-identical between the two, and all 7 `snesrecomp_target_*` CMake helpers
exist in both, so the recompiled code itself is portable; it is the surrounding
runtime headers that diverge. Hence: **cherry-pick the small, additive, guarded
Vita delta onto `eab7bcb`.** That delta is also the reusable artifact for
ActRaiser 2 (also on upstream) and a candidate to upstream into `mstan/snesrecomp`.

---

## 1. Prerequisites — install VitaSDK (WSL Ubuntu)

> HEAVY/MEDIUM run — **hold a WSL Director ticket first**. vdpm installs a
> *prebuilt* immutable SDK archive (download + extract, not a from-source
> toolchain build), so it is network-bound more than CPU-bound.

```bash
export VITASDK=$HOME/vitasdk           # user-local; no sudo needed
export PATH=$VITASDK/bin:$PATH
cd ~/vdpm                               # git clone https://github.com/vitasdk/vdpm (already done)
./bootstrap-vitasdk.sh                  # downloads + installs the SDK archive into $VITASDK
./install-all.sh                        # installs the dolce/vdpm packages (SDL2, zlib, stubs, ...)
# sanity:
arm-vita-eabi-gcc --version
ls $VITASDK/share/vita.toolchain.cmake $VITASDK/share/vita.cmake
```

Put the two `export` lines in `~/.bashrc` (or source them each session). The
SDL2-for-Vita port (it provides the GXM-backed `SDL_Renderer`) comes with
`install-all.sh`; confirm with `ls $VITASDK/arm-vita-eabi/lib/libSDL2.a`.

---

## 2. Framework transplant (the Vita delta) — on the `vita-port` branch

The `vita-port` branch lives in the superproject; the `snesrecomp`, `recomp-ui`
and (nested) `recomp-persistence-core` submodules stay pinned at their **upstream**
commits, and the Vita delta is applied as the `patches/vita/` patches (below). The delta is **additive and guarded** (`#if defined(__vita__)`
/ `if(VITA)`), so the desktop/Android build is untouched. Reference source:
`~/quintet/babel/snesrecomp/...` (the babel-recomp fork).

> **Building from the public repo (outsiders):** the pushed `vita-port` branch pins the
> `snesrecomp` and `recomp-persistence-core` submodules at their **upstream** commits — the
> Vita framework changes exist only in the author's local submodule clone, NOT on the public
> repo (checked: main pins eab7bcb4 / 9814d6c, which exist upstream). After
> `git submodule update --init --recursive`, apply the three patches from the repo root `$REPO`:
>   git -C snesrecomp apply $REPO/patches/vita/snesrecomp.patch
>   git -C recomp-ui apply $REPO/patches/vita/recomp-ui.patch
>   git -C snesrecomp/external/shared-cores/recomp-persistence-core apply $REPO/patches/vita/recomp-persistence-core.patch
> Then configure/build per section 3. (snesrecomp.patch = vita_host.c/vita_stubs.c/host_main.c/
> runner.cmake/codegen_host_none.c; recomp-ui.patch = the 1-line SDL2 launcher test_hidden fix;
> recomp-persistence-core.patch = the SSIZE_MAX define.)

### 2a. New file: `snesrecomp/runner/src/desktop/vita_host.c`
Vita start-up: sets CPU/GPU clocks (ScePower), creates `ux0:/data/unsquadron-recomp/`,
copies the bundled data from `app0:/bundle/` once per version, applies `env.txt`
diagnostic switches, sets newlib heap (192 MB) + main-thread stack (1 MB).
Adapted from babel's `vita_host.c` with the data dir renamed
`babel-recomp` -> `unsquadron-recomp`. Exposes `const char *Vita_Startup(const char *version)`.

### 2b. `snesrecomp/runner/runner.cmake` — inside `snesrecomp_target_desktop_host`
- add `elseif(VITA) target_sources(${target} PRIVATE .../vita_host.c)`;
- wrap the OpenGL presenter: `if(NOT VITA) snesrecomp_target_opengl(${target}) endif()`
  (the Vita has no desktop GL — it presents through SDL's GXM-backed renderer;
  the `kOutputMethod_SDL` path already exists upstream);
- exclude VITA from the RetroAchievements curl backend (RA is OFF by default anyway).

### 2c. `snesrecomp/runner/src/desktop/host_main.c` — guarded sites
The one **critical** addition, early in `snesrecomp_desktop_main` (right after the
signal handlers, before any file is opened):
```c
#if defined(__vita__)
  { const char *dir = Vita_Startup(game && game->build_version ? game->build_version : "dev");
    chdir(dir); setenv("SNESRECOMP_REWIND", "0", 0); }
#endif
```
babel also (a) forces the SDL renderer when the window has no GL
(`SNESRECOMP_HAS_GL_PRESENTER` fallback — on upstream, select `kOutputMethod_SDL`
+ `g_renderer_funcs = kSdlRendererFuncs` before `SDL_CreateWindow`, and drop
`SDL_WINDOW_OPENGL` from `g_win_flags`), and (b) skips 4x Mode-7 on Vita. Upstream's
exe-path indirection differs from babel's `snesrecomp_set_exe_path`; on upstream the
`chdir(dir)` above is usually enough (the host reads data from the cwd). **These three
host_main.c points are the ones to verify against the compiler** (see §5 gaps).

### 2d. Trivial guards
- `snesrecomp/runner/src/desktop/host_logs.c`: add `#elif defined(__vita__) return "PlayStation Vita";` to the platform-name switch.
- `snesrecomp/runner/src/launcher_picker.c`: add `__vita__` to the "no native file chooser" branch (uses the launcher's own file list).

### 2e. Superproject `CMakeLists.txt` — VPK packaging (appended at end)
```cmake
if(VITA)
  include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
  set(_v ${CMAKE_SOURCE_DIR}/res/vita)
  target_link_options(UNSquadronSNESRecomp PRIVATE -Wl,-q)
  target_link_libraries(UNSquadronSNESRecomp PRIVATE ScePower_stub)
  vita_create_self(eboot.bin UNSquadronSNESRecomp UNSAFE)
  # VERSION "XX.YY": YY = minor*10 + patch, so each release reads as newer.
  string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _ "${GAME_RELEASE_VERSION}")
  set(_vmaj "${CMAKE_MATCH_1}"); set(_vpatch "${CMAKE_MATCH_4}")
  if(_vpatch STREQUAL "") set(_vpatch 0) endif()
  math(EXPR _vmin "${CMAKE_MATCH_2} * 10 + ${_vpatch}")
  if(_vmaj LESS 10) set(_vmaj "0${_vmaj}") endif()
  if(_vmin LESS 10) set(_vmin "0${_vmin}") endif()
  vita_create_vpk(UNSquadron-Recomp.vpk UNSQ00001 eboot.bin
    VERSION ${_vmaj}.${_vmin}
    NAME "U.N. Squadron"
    FILE ${_v}/sce_sys/icon0.png sce_sys/icon0.png
         ${_v}/sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
         ${_v}/sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
         ${_v}/sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml)
endif()
```
`TITLEID = UNSQ00001` (9 chars). The ROM is **not** bundled — the player supplies it (section 4).

### 2f. `res/vita/sce_sys/` assets
`icon0.png` (128x128), `livearea/contents/{bg.png (840x500), startup.png (280x158)}`,
`template.xml`. Placeholder art is committed; replace with real key art before release.

---

## 3. Build the VPK

```bash
export VITASDK=$HOME/vitasdk; export PATH=$VITASDK/bin:$PATH
cd ~/UNSquadronSNESRecomp
cmake -S . -B build-vita -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake \
  -DVITA=1 -DCMAKE_BUILD_TYPE=Release
cmake --build build-vita -j1        # HEAVY — hold a ticket
# result: build-vita/UNSquadron-Recomp.vpk
```
Verify the VPK is well-formed (it is a zip):
```bash
unzip -l build-vita/UNSquadron-Recomp.vpk    # expect eboot.bin, sce_sys/param.sfo, icon0.png, livearea/...
```

---

## 4. Player install (bring-your-own-ROM — no game data shipped)

1. Jailbroken Vita (HENkaku/Enso) with **VitaShell**.
2. Copy `UNSquadron-Recomp.vpk` to the Vita, open it in VitaShell, press **X** to install.
3. First launch creates `ux0:/data/unsquadron-recomp/`. Copy **your own** U.N.
   Squadron (USA) SNES ROM there as `rom.sfc` (or whatever the launcher expects —
   see the launcher's file list). Saves/config/mods live in the same folder.
4. Controls: D-pad = move, circle/cross = fire/weapon, triangle/square as mapped, START = pause/launcher,
   SELECT as mapped. (Confirm the exact map against `host_main.c` pad bindings.)

The `.vpk` contains **only** recompiled code + host + Live-Area art. No ROM, no SNES assets.

---

## 5. Known gaps / things to verify at the compiler (status: NOT yet built — VitaSDK pending)

1. **host_main.c integration** (section 2c) — the 3 guarded sites are written against
   babel's structurally-different host; verify the SDL-renderer-without-GL
   selection actually takes on upstream (upstream has `kOutputMethod_SDL` /
   `kSdlRendererFuncs` / the `RendererFuncs` contract, so the foundation exists).
2. **exe/data path** — upstream has no `snesrecomp_set_exe_path`; rely on `chdir`
   to the data dir. If the host still resolves data relative to argv[0], add an
   upstream-appropriate setter.
3. **SDL2-Vita quirks** — single window, no `SDL_WINDOW_OPENGL`, audio device
   open, touch -> pad. Expect a few link errors for GL symbols to resolve by the
   `if(NOT VITA)` opengl skip.
4. **rcheevos** — babel patches `third_party/rcheevos/src/rc_compat.h`; only needed
   if RA is enabled (it is OFF), so likely skippable.
5. **Performance** — Vita clocks are maxed in `vita_host.c` (CPU 444/GPU 222). A
   65816 recomp of a shmup should be comfortable, but unmeasured until it boots.

---

## Credits & licences
- Framework: **snesrecomp** (`mstan/snesrecomp`, RetroPortingToolkit), PolyForm
  Noncommercial 1.0.0. The Vita host is derived from the **`mrOt4/babel-recomp`**
  fork's `vita_host.c` and multi-platform host work.
- VitaSDK (MIT-ish component licences), SDL2.
- U.N. Squadron (c) Capcom — not included; players bring their own ROM.
- The U.N. Squadron port glue and this recipe were built with Claude (Anthropic)
  under the maintainer's supervision.

---
## Build status (live)
- **2026-12-29:** VitaSDK **installed & verified** at `~/vitasdk` (arm-vita-eabi-gcc 15.2.0,
  SDL2-vita `libSDL2.a`, `vita-pack-vpk`, `$VITASDK/share/vita.toolchain.cmake`). On the Director tools list.
- The full Vita delta (sections 2a-2f) is **staged and committed** on `vita-port` branches in an
  isolated worktree `~/uns-vita` (superproject + its own snesrecomp/recomp-ui clones), so the shared
  `~/UNSquadronSNESRecomp` checkout used by the main U.N. Squadron session is untouched. Includes the
  recomp-ui `test_hidden` fix and the `launcher_picker.c` console guard.
- **Testing:** the user has a homebrew (HENkaku/Enso) PS Vita and can side-load+run the VPK on real
  hardware later (cannot test on Windows). So real-hardware validation is the acceptance path; an
  emulator smoke-test is optional.
- **Next:** first cross-compile (queued at the WSL Director). On build: resolve any remaining POSIX/GL
  gaps, add the post-config `g_config.output_method = kOutputMethod_SDL` override (field exists upstream),
  package + verify the `.vpk`, then measure speed.

---
## 6. Packaging the Vita build (project convention)

Follows `WSL-DIRECTOR/BUILDS-WINDOWS-STEAMDECK.md` (Quintet's shape) adapted to a `.vpk`:

- **Interpreter-only by default:** build the Vita target with `-DSNESRECOMP_INTERPRETER_ONLY=ON`
  (as Quintet's PC builds do) so the `.vpk` holds **no ROM-derived code** — the player brings
  their own ROM. U.N. Squadron is already almost fully interpreted, so this costs little speed and
  keeps the package cleanly distributable. If the upstream pin lacks the option, add it by patch
  (see Quintet `tests/rc1.sh`). A `.vpk` that DOES ship recompiled code is "derived from the game"
  and must be flagged to the Network Overlord.
- **Fixed names, every build:** `UNSquadron-Vita.vpk`, beside it `UNSquadron-Vita-README.txt` and
  `UNSquadron-Vita-TESTING.md`.
- **`UNSquadron-Vita-README.txt`** (mirrors the PC `<Game>-README.txt` shape): every build with date
  and the **eboot/VPK CRC32**, newest first; which ROM and its CRC32; how to install (VitaShell) and
  where to drop the ROM (`ux0:/data/unsquadron-recomp/`); controls; what's new; known faults; credits
  and licence.
- **`UNSquadron-Vita-TESTING.md`:** what to try on the Vita (boot, mission 1, save/load, speed).
- **Verify before sending:** the `.vpk` is a zip — `unzip -l` must show `eboot.bin`,
  `sce_sys/param.sfo`, icon/livearea, and **no ROM, save, or ROM bytes**.
- **Delivery:** the `.vpk` + its README/TESTING go to Laniker ("Claude Projects"/U.N. Squadron) via
  the Network Overlord (UPLOAD), replacing older versions. Never to GitHub (src/gen and anything
  built from it stay off GitHub).
- **Acceptance:** the user side-loads and runs it on their homebrew Vita.

---
## ✅ BUILT (2026-12-29)
`build-vita/UNSquadron-Vita.vpk` built cleanly. Contents: `eboot.bin` (1.88 MB),
`sce_sys/param.sfo`, icon0 + livearea. **No ROM/save/game data.** VPK 1.8 MB,
CRC32 `46AB7111`; eboot CRC32 `BC2606A1`.

Exact gaps fixed to build on VitaSDK (all on the `vita-port` branches; portable
copies in `patches/vita/`):
1. **Launcher skipped on Vita** (`if(NOT VITA)` around `recomp_target_launcher_ui`)
   + `snesrecomp_codegen_host_none.c` — the Dear ImGui launcher needs desktop GL;
   the Vita boots straight to the game (console pattern, mirrors babel-recomp).
2. **`SSIZE_MAX`** undefined in `recomp-persistence-core/atomic_file.c` — newlib;
   guarded `#define SSIZE_MAX LONG_MAX`.
3. **Link stubs** (`vita_stubs.c`): no-op desktop-GL symbols (`snesrecomp_opengl_*`,
   `OpenGLRenderer_*`) + ENOSYS stubs for `dup2/execv/posix_spawn/readlink/waitpid`
   (newlib has no fork/exec).
4. **Renderer:** `host_main.c` forces `g_config.output_method = kOutputMethod_SDL`
   on Vita → GXM-backed SDL_Renderer; the desktop-GL path is never executed.
5. `src/gen` (ROM-derived, gitignored) copied from the local build; **not committed**.
   This pilot eboot contains recompiled code → "derived from the game": Laniker
   only (via Network Overlord), never GitHub.

**Not yet done:** run on real Vita hardware (user has a homebrew Vita); measure
speed (interpreter-heavy → the key viability question); real Live-Area art;
optional clean interpreter-only/setup-host variant for free distribution.

### Required notices (PolyForm NC 1.0.0, carried from Babel Recomp)
The Vita host is adapted from https://github.com/mrOt4/babel-recomp (mr0ta). Its
LICENSE requires these to travel with copies (also in the repo `NOTICE`):
  Required Notice: Copyright (c) 2026 mr0ta (Babel Recomp, the Illusion of Gaia port)
  Required Notice: Copyright (c) 2026 Matthew Stanley (project scaffold and the snesrecomp framework)
Note: the UNSquadronSNESRecomp repo is PUBLIC; a pushed vita-port branch is visible to anyone.
