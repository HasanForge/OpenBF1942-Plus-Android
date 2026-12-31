# Android

The game window on Android, built as an APK (`arm64-v8a`). It uses SDL2 and OpenGL ES 3.0
(the same renderer as the desktop build's `--gles`). Version 0.4.0-android starts and plays on a
phone. Version 0.5.0-android adds touch controls: the menu and the spawn screen take taps as a
mouse pointer, and a game shows the buttons below. A keyboard, mouse or gamepad still works.
Version 0.5.1-android makes the game faster on phones: the 3D scene is drawn at 75 % of the
screen size and stretched, items outside the view are not drawn, and hidden soldiers are not posed.
Version 0.5.2-android writes a log file for crash reports and falls back to full-size drawing if
the phone's graphics driver refuses the smaller scene target or its shader. Version 0.5.3-android
reads touches as fingers in the menus and on the spawn screen too, so fire, zoom and the settings
screens always respond. Version 0.5.4-android makes the single player campaign play (START starts
the campaign's levels in order, the next one after each round, victory or defeat), adds the Class
touch button (the keyboard M key does the same) to change the team's class, and keeps the dead
body facing the way it fell when you move the camera.

## Install and run

1. Download the APK `OpenBF1942-Plus-v0.5.4-android.apk` from the release
   [v0.5.4-android](https://github.com/HasanForge/OpenBF1942-Plus-Android/releases/tag/v0.5.4-android),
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

## Touch controls

In a game (not in the menu or on the spawn screen) the screen shows these controls, drawn from the
icon sheet `assets/touch_icons.tga`:

| Where | Control | Action |
|---|---|---|
| Left half | move stick | Touch anywhere and drag: up / down moves forward / back, left / right steers. In a vehicle it is throttle and rudder. |
| Right half, not on a button | look | Drag to turn the view. In a vehicle it aims the turret. |
| Bottom right, large | fire | Hold to fire. |
| Above fire | zoom | Hold to toggle the weapon's zoom; in a vehicle it is the alternate trigger. |
| Left of fire | crouch | Hold to crouch. |
| Below crouch | lie | Tap to lie down or get up. |
| Above zoom | run | Tap to switch running and slow walking; the icon dims while walking. |
| Above the stick | jump, reload, use, switch | Jump and reload: hold. Use: tap (get in or out of a vehicle). Switch: tap to show the weapon bar and step to the next weapon; then tap fire to take it. |
| Top right | map, scores, menu, class | Map: tap to open or close the large map. Scores: hold to show the scoreboard. Menu: tap to open the pause menu (or the spawn screen when the game was started with `args.txt`). Class (helmet icon): tap to change your class (the keyboard M key does the same). |

A finger keeps the zone it went down on until it lifts, so a thumb can slide over the screen
without pressing another button. The engine never makes mouse clicks from a finger on Android:
the menu and the spawn screen read the finger itself as the pointer.

On a desktop screen the same controls can be tried: `obf_mapview --touch` draws them and uses the
mouse as one finger (keyboard still works).

## Speed

On a phone the 3D scene is drawn at 75 % of the screen size and then stretched over the screen;
the HUD and the touch buttons stay at full size. Add `--render-scale` to `args.txt` to change it
(0.25 to 1): a lower value is faster and softer, `--render-scale 1` is the sharpest.

The engine also skips items outside the camera's view and stops posing soldiers that are out of
view or farther than 300 m. If the phone's driver refuses the offscreen target or its shader,
the engine prints a line and draws the scene at full size instead.

The engine writes its messages to `log.txt` in the app's files folder, next to `BF1942`. The
file has a timing line every 5 seconds (frame time, then the game, sound and draw parts of the
slowest frame). After a crash it ends with the signal and a stack trace. Send it with a bug
report.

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
It also packs the touch icon sheet as `assets/touch_icons.tga` in the APK.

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
| `assets/touch_icons.tga` | white icons of the touch buttons: a 4 x 4 sheet of 256 x 256 px cells, run-length TGA (cell order: move, look, fire, zoom / crouch, lie, run, jump / reload, use, switch, map / scores, menu, class, empty) |
| `build.sh` | builds SDL2, the engine, and the signed APK |
| `../engine/touch.h`, `../engine/touch.cpp` | touch zones, multi-touch state, the ControlMap inputs they drive and the button quads |
| `debug.keystore` | debug signing key (password `android`), shared so every build has the same signature |
| `../engine/mapview.cpp` | `main()`: under `__ANDROID__` it fills in folder, mod, `--menu`, `--gles` when no arguments are given |
