#!/usr/bin/env bash
# Builds an Android APK (arm64-v8a) of OpenBF1942-Plus.
#
# Needs: JDK 17 (JAVA_HOME), Android SDK with platform android-34, build-tools 34.0.0 and an NDK r26+ (ANDROID_HOME
# or ANDROID_SDK_ROOT / ANDROID_NDK_HOME), CMake 3.20+, git, python3, and the SDL2 source (SDL2_SRC, release-2.30.x).
# SDL2 is built once into SDL2_PREFIX (default android/.sdl2) when its libSDL2.so is not there yet.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ANDROID_DIR="$ROOT/android"
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}"
NDK="${ANDROID_NDK_HOME:-$(ls -d "$SDK"/ndk/* 2>/dev/null | sort -V | tail -1)}"
if [ -z "${JAVA_HOME:-}" ]; then JAVA_HOME="$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")"; fi
SDL2_SRC="${SDL2_SRC:-}"
SDL2_PREFIX="${SDL2_PREFIX:-$ANDROID_DIR/.sdl2}"
BUILD="${BUILD_DIR:-$ANDROID_DIR/.build}"
ABI="arm64-v8a"
API=24
BT="$SDK/build-tools/34.0.0"
PLATFORM="$SDK/platforms/android-34"
OUT="$BUILD/OpenBF1942-Plus.apk"

[ -n "$NDK" ] && [ -d "$NDK" ] || { echo "no Android NDK found: set ANDROID_NDK_HOME" >&2; exit 1; }
[ -x "$JAVA_HOME/bin/javac" ] || { echo "no JDK found: set JAVA_HOME" >&2; exit 1; }
[ -d "$PLATFORM" ] && [ -d "$BT" ] || { echo "need platform android-34 and build-tools 34.0.0 in $SDK" >&2; exit 1; }
mkdir -p "$BUILD"

# 1. SDL2 for Android (shared library, zlib licence).
if [ ! -f "$SDL2_PREFIX/lib/libSDL2.so" ]; then
  [ -n "$SDL2_SRC" ] && [ -d "$SDL2_SRC" ] || { echo "set SDL2_SRC to the SDL2 source tree (e.g. SDL2-2.30.10)" >&2; exit 1; }
  echo "== building SDL2 for $ABI"
  cmake -S "$SDL2_SRC" -B "$BUILD/sdl2" -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="$ABI" -DANDROID_PLATFORM="android-$API" -DCMAKE_BUILD_TYPE=Release \
    -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF -DCMAKE_INSTALL_PREFIX="$SDL2_PREFIX"
  cmake --build "$BUILD/sdl2" -j"$(nproc)"
  cmake --install "$BUILD/sdl2"
fi

# 2. Engine: libmain.so (engine/mapview.cpp + all of obf, obf_render).
echo "== building the engine for $ABI"
cmake -S "$ROOT" -B "$BUILD/engine" -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI="$ABI" -DANDROID_PLATFORM="android-$API" -DCMAKE_BUILD_TYPE=Release -DSDL2_DIR="$SDL2_PREFIX"
cmake --build "$BUILD/engine" --target main -j"$(nproc)"

# 3. Resources + manifest.
echo "== packaging"
rm -rf "$BUILD/apk" && mkdir -p "$BUILD/apk/gen" "$BUILD/apk/classes" "$BUILD/apk/dex" "$BUILD/apk/java"
"$BT/aapt2" compile --dir "$ANDROID_DIR/res" -o "$BUILD/apk/res.zip"
"$BT/aapt2" link -I "$PLATFORM/android.jar" --manifest "$ANDROID_DIR/AndroidManifest.xml" \
  --java "$BUILD/apk/gen" -o "$BUILD/apk/base.apk" --min-sdk-version "$API" --target-sdk-version 34 "$BUILD/apk/res.zip"

# 4. Java: SDLActivity and its helpers from the SDL2 source, plus MainActivity and R.
[ -n "$SDL2_SRC" ] && [ -d "$SDL2_SRC/android-project/app/src/main/java" ] || { echo "set SDL2_SRC to the SDL2 source tree" >&2; exit 1; }
cp -r "$SDL2_SRC/android-project/app/src/main/java/org" "$BUILD/apk/java/"
cp -r "$ANDROID_DIR/java/com" "$BUILD/apk/java/"
"$JAVA_HOME/bin/javac" -encoding UTF-8 -source 8 -target 8 -Xlint:-options -classpath "$PLATFORM/android.jar" \
  -d "$BUILD/apk/classes" $(find "$BUILD/apk/java" "$BUILD/apk/gen" -name '*.java')

# 5. Dalvik bytecode.
"$BT/d8" --release --lib "$PLATFORM/android.jar" --min-api "$API" --output "$BUILD/apk/dex" $(find "$BUILD/apk/classes" -name '*.class')

# 6. Native libraries, classes.dex and the touch icons into the APK, aligned and signed with a debug key.
python3 - "$BUILD/apk/base.apk" "$BUILD/apk/unsigned.apk" "$BUILD/apk/dex/classes.dex" \
  "$SDL2_PREFIX/lib/libSDL2.so" "$BUILD/engine/libmain.so" "$ABI" "$ANDROID_DIR/../assets/touch_icons.tga" <<'PY'
import sys, zipfile
base, out, dex, sdl, main, abi, touch_icons = sys.argv[1:]
with zipfile.ZipFile(base) as z, zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as w:
    for item in z.infolist():
        w.writestr(item, z.read(item))
    w.write(dex, "classes.dex")
    w.write(sdl, f"lib/{abi}/libSDL2.so")
    w.write(main, f"lib/{abi}/libmain.so")
    w.write(touch_icons, "assets/touch_icons.tga")
PY
"$BT/zipalign" -f 4 "$BUILD/apk/unsigned.apk" "$BUILD/apk/aligned.apk"
KS="${KEYSTORE:-$BUILD/debug.keystore}"
if [ ! -f "$KS" ]; then
  "$JAVA_HOME/bin/keytool" -genkeypair -keystore "$KS" -storepass android -keypass android -alias androiddebugkey \
    -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US" >/dev/null
fi
"$BT/apksigner" sign --ks "$KS" --ks-pass pass:android --key-pass pass:android --out "$OUT" "$BUILD/apk/aligned.apk"
echo "APK: $OUT"
