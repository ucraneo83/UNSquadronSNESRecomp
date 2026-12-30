# Building the Steam Deck and Windows versions

Both are built in WSL from a clean clone with its submodules, and hold no code
made from the game. First apply the engine patch (the build without ROM-made
code, and the hooks for the settings menu):

    git -C snesrecomp apply ../patches/snesrecomp-host.patch

Common options: `-G Ninja -DCMAKE_BUILD_TYPE=Release -DSNESRECOMP_INTERPRETER_ONLY=ON`.
SDL3 (the default) is linked in; the launcher does not compile with SDL2 at the
pinned version.

**Steam Deck** adds:

    -DSDL_X11_XTEST=OFF -DLIBC_HAS_STRLCPY= -DLIBC_HAS_STRLCAT=
    -DLIBC_HAS_WCSLCPY= -DLIBC_HAS_WCSLCAT=
    -DCMAKE_C_FLAGS="-include $PWD/patches/glibc_compat.h"
    -DCMAKE_CXX_FLAGS="-include $PWD/patches/glibc_compat.h"
    -DCMAKE_EXE_LINKER_FLAGS=-static-libgcc

Then `objdump -T PROGRAM | grep -oE 'GLIBC_[0-9.]+' | sort -Vu | tail -1` must
say 2.35 or lower. The header comes from the Quintet Enhanced Recomp project,
with more functions added.

**Windows** adds a toolchain file for llvm-mingw and
`-DCMAKE_EXE_LINKER_FLAGS=-static`.

`tools/pack.py` packs both and stops if it finds ROM bytes or private details.

**Android** (`android/`): the same game code as a library in a small app, which asks for the ROM, draws touch
buttons and keeps the moment when it goes to the background. With the engine patch applied and the NDK (r27 or
later), the Android SDK 34, a JDK 17 and gradle 8.7 at hand:

    ANDROID_NDK_HOME=... SDL3_SRC=... BUILD_NUMBER=6 ROM=... bash android/build_apk.sh OUT.apk

The APK holds no ROM and no code made from the game; `android/check_apk.py` stops the build otherwise.
