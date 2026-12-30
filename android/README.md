# Android

The game window on Android, built as an APK (`arm64-v8a`). It uses SDL2 and OpenGL ES 3.0
(the same renderer as the desktop build's `--gles`). Version 0.4.0-android starts and plays on a
phone. Touch controls are not there yet: this build plays with a keyboard, mouse or gamepad.

## Install and run

1. Download the APK `OpenBF1942-Plus-v0.4.0-android.apk` from the release
   [v0.4.0-android](https://github.com/HasanForge/OpenBF1942-Plus-Android/releases/tag/v0.4.0-android),
   or build it with `android/build.sh` (see below).
2. Install it on the phone: `adb install OpenBF1942-Plus.apk`, or copy the APK to the phone
   and open it (allow "install unknown apps" for the file manager).
3. Copy your own retail BF1942 install (the folder that holds `Mods/bf1942/init.con`) to the app's
   external files folder. No game data is part of the APK.

   With a USB cable: `adb push <BF1942_DIR> /sdcard/Android/data/com.openbf1942.plus/files/BF1942`.
   Or use a file manager: the folder is under `Android/data/com.openbf1942.plus/files/`.
   The engine also looks in the app's internal files folder and in `/sdcard/BF1942`.

4. Start **OpenBF1942-Plus**. With no arguments it opens the original menu (`--menu --gles`) with
   mod `bf1942`.

### Start without the menu (optional)

Put an `args.txt` in `/sdcard/Android/data/com.openbf1942.plus/files/` (or the internal files
folder). The words in it are the usual command-line arguments of `obf_mapview`, for example:

```
/sdcard/Android/data/com.openbf1942.plus/files/BF1942 bf1942 El_Alamein --play 1 --gles
```

## Build

Needs: JDK 17, Android SDK with platform android-34 and build-tools 34.0.0, an NDK (r26 or
newer), CMake 3.20 or newer, git, python3, and the SDL2 source (release 2.30.x, for its Android
Java classes and the cross-built `libSDL2.so`).

```sh
export ANDROID_HOME=<android-sdk>
export ANDROID_NDK_HOME=<android-sdk>/ndk/<version>
export JAVA_HOME=<jdk-17>
export SDL2_SRC=<SDL2-2.30.x source folder>
./android/build.sh
```

The script builds SDL2 once into the android folder's `.sdl2` (or `SDL2_PREFIX`), then builds the engine
(`libmain.so` from `engine/mapview.cpp` and the Jolt Physics dependency), then packages and signs
the APK as `OpenBF1942-Plus.apk` in the android folder's `.build` folder. Set `BUILD_DIR` to build elsewhere.

A release whose tag ends in `-android` is published: `.github/workflows/android-release.yml` runs
this script on GitHub and attaches the APK to the release. It signs with `debug.keystore` from this
folder (`KEYSTORE` overrides it), the same key as the v0.4.0-android build, so an update installs
over an older build. The key is the usual Android debug key, not a secret.

## Files

| File | Role |
|---|---|
| `AndroidManifest.xml` | package `com.openbf1942.plus`, OpenGL ES 3.0 required, landscape, fullscreen |
| `java/com/openbf1942/plus/MainActivity.java` | SDL activity; reads `args.txt` for the engine's arguments |
| `res/values/` | app name and fullscreen theme |
| `build.sh` | builds SDL2, the engine, and the signed APK |
| `debug.keystore` | debug signing key (password `android`), shared so every build has the same signature |
| `../engine/mapview.cpp` | `main()`: under `__ANDROID__` it fills in folder, mod, `--menu`, `--gles` when no arguments are given |
