#!/bin/bash
# Build the Android app: bash android/build_apk.sh OUT.apk
#   ANDROID_NDK_HOME  the NDK (r27 or later)          SDL3_SRC  the SDL source tree the other builds use
#   ANDROID_HOME, JAVA_HOME and gradle on the PATH    JOBS      compiler processes (1)
#   GRADLE_ARGS       for example --offline
#   BUILD_NUMBER      shown as "build N"; must rise, or Android refuses the update
#   SIGN              the release signing script, called with IN.apk OUT.apk; without it: this machine's debug key
#   ROM               optional: your ROM, to prove that no piece of it is in the APK
# Needs the engine patch applied (docs/BUILD.md). No code made from the game goes in.
set -eu -o pipefail
OUT=$(realpath -m "$1"); cd "$(dirname "$0")/.."; ROOT=$PWD
: "${ANDROID_NDK_HOME:?}" "${ANDROID_HOME:?}" "${SDL3_SRC:?}" "${BUILD_NUMBER:?}"
sha=$(sed -n 's/^expected_sha256 *= *//p' rom_identity.txt)
grep -q "\"$sha\"" android/app/src/main/java/recomp/unsquadron/Rom.java || { echo "Rom.java and rom_identity.txt differ"; exit 1; }
grep -q SNESRECOMP_INTERPRETER_ONLY snesrecomp/runner/runner.cmake || { echo "engine patch not applied"; exit 1; }
BIN=$(echo "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin); N=android/app/build-native
rm -rf "$N"; mkdir -p "$N/assets/licenses"
for abi in ${ABIS:-arm64-v8a}; do
    cmake -S . -B "build-android/$abi" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_static \
        -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
        -DRECOMP_PERSISTENCE_ZLIB=BUNDLED `# before API 28 the system one lacks uncompress2` \
        -DSNESRECOMP_INTERPRETER_ONLY=ON -DFETCHCONTENT_SOURCE_DIR_SDL3="$SDL3_SRC"
    cmake --build "build-android/$abi" -j"${JOBS:-1}" --target UNSquadronSNESRecomp -- -k 0
    lib=$(find "build-android/$abi" -name libmain.so | head -1)
    names=$("$BIN/llvm-nm" -D --defined-only "$lib")   # whole first: grep -q on the pipe would end nm early
    for f in SDL_main JNI_OnLoad Java_recomp_unsquadron_GameActivity_nativeButtons Java_recomp_unsquadron_GameActivity_nativeMenu; do
        grep -q " $f\$" <<< "$names" || { echo "$f is missing in $lib"; exit 1; }
    done
    mkdir -p "$N/jniLibs/$abi"; "$BIN/llvm-strip" --strip-unneeded -o "$N/jniLibs/$abi/libmain.so" "$lib"
done
cp android/about.txt "$N/assets/"
cp LICENSE "$N/assets/licenses/LICENSE.txt"
cp snesrecomp/LICENSE "$N/assets/licenses/LICENSE-snesrecomp.txt"
cp recomp-ui/LICENSE "$N/assets/licenses/LICENSE-recomp-ui.txt"
cp snesrecomp/THIRD_PARTY_ATTRIBUTION.md "$N/assets/licenses/THIRD_PARTY_ATTRIBUTION.txt"
cp "$SDL3_SRC/LICENSE.txt" "$N/assets/licenses/LICENSE-SDL3.txt"
(cd android && gradle --no-daemon -q ${GRADLE_ARGS:-} assembleRelease -PsdlDir="$SDL3_SRC" -PbuildNumber="$BUILD_NUMBER" -PbuildName="build $BUILD_NUMBER")
APK=android/app/build/outputs/apk/release/app-release.apk
if [ -n "${SIGN:-}" ]; then sh "$SIGN" "$APK" "$OUT"; else cp "$APK" "$OUT"; echo "signed with the debug key only: not for players"; fi
"$ANDROID_HOME"/build-tools/34.0.0/apksigner verify "$OUT" && echo "signature valid"
python3 "$ROOT/android/check_apk.py" "$OUT" ${ROM:+"$ROM"}
