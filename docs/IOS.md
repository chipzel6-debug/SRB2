# Sonic Robo Blast 2 on iOS

This document describes the iOS port in this repository. It targets the latest
official SRB2 source, version **2.2.15**, and builds an iPhone/iPad app bundle
(`SonicRoboBlast2.app`) packaged as an `.ipa`.

## Status

- The port is implemented as a native iOS build of the existing SDL2 backend.
  It uses the software renderer, the official game data, and an on-screen touch
  gamepad.
- The iOS build must run on macOS with Xcode and the iOS SDK. An unsigned IPA
  is produced by `scripts/ios/build_ipa.sh`; a signed IPA can be produced when
  Apple signing credentials are available.
- **The Xcode iOS build and IPA packaging work in CI.** GitHub Actions run
  [52199763411](https://github.com/chipzel6-debug/SRB2/actions/runs/52199763411)
  (commit `3f7eacb2f`) completed successfully. Its downloaded
  `SRB2-iOS-unsigned-ipa` artifact (id `18011809963`, 175,980,922 bytes, created
  2026-12-28T01:27:12Z) holds `SRB2-iOS-unsigned.ipa` with the arm64 app, the
  game data, the compiled app icon, and the compiled launch screen. Earlier
  successful runs
  [52192562401](https://github.com/chipzel6-debug/SRB2/actions/runs/52192562401)
  (commit `7661d0413`) and
  [52188930578](https://github.com/chipzel6-debug/SRB2/actions/runs/52188930578)
  (commit `8b1632dd8`) built `SonicRoboBlast2.app` for arm64 with Xcode 26.6 and
  the iOS 26.5 SDK and packaged the game data. The downloaded IPA from run
  52192562401 had no app icon or launch screen.
- The IPA is unsigned and has not been installed or run on an iPhone or iPad.
  Signing, installation, audio, touch input in game, controllers, and online
  play on a device are not verified yet; see [Verification](#verification).
- The GitHub Actions workflow `.github/workflows/ios-ipa.yml` builds the
  unsigned IPA on a `macos-26-intel` runner. Start it from the Actions tab (or
  push a `v*` tag) and download the `SRB2-iOS-unsigned-ipa` artifact from the
  run page. Artifact downloads need a GitHub login; for this public repository,
  the latest successful artifact for a branch can also be downloaded without a
  login through [nightly.link](https://nightly.link).

## Requirements

- macOS 13 or newer with Xcode 15 or newer and the iOS SDK installed. CI uses
  Xcode 26.6 with the iOS 26.5 SDK on a `macos-26-intel` runner.
- CMake 3.24 or newer.
- Command line tools available on macOS: `xcodebuild`, `xcrun`, `zip`,
  `unzip`, `ditto`, `curl`, `plutil`, `shasum`.
- Internet access during the first configure/build (to fetch SDL2,
  SDL2_mixer, and the official SRB2 assets) unless they are already cached.

The dependencies are pinned and built statically from source:

| Dependency | Version | Source | Notes |
| --- | --- | --- | --- |
| SDL2 | 2.32.10 | fetched by CMake | UIKit video/audio, GameController-backed controllers |
| SDL2_mixer | 2.8.2 | fetched by CMake | Ogg Vorbis (STB), MP3 (minimp3), FLAC (drflac), WAVE |
| zlib | 1.3.1 | bundled in `libs/zlib` | static library only |
| libpng | 1.6.37 | bundled in `libs/libpng-src` | APNG-patched libpng used by SRB2 |

## Building the IPA

Run the build on macOS from the repository root:

```sh
chmod +x scripts/ios/build_ipa.sh
./scripts/ios/build_ipa.sh
```

The script:

1. Downloads the official `SRB2-v2215-Full.zip` asset package (179 MB) from
   the SRB2 2.2.15 GitHub release and verifies its SHA-256 checksum.
2. Configures CMake with the Xcode generator, the `iphoneos` SDK, and `arm64`.
3. Builds `SonicRoboBlast2.app` with the icons, launch screen, and
   `Info.plist` embedded, then copies the game data into the app bundle with
   the `SRB2_iOS_bundle_assets` helper target. It stops with an error if
   `Info.plist`, the executable, the game data, `Assets.car`, or
   `LaunchScreen.storyboardc` is missing from the app bundle.
4. Packages `Payload/SonicRoboBlast2.app` into
   `dist/SRB2-2.2.15-iOS-unsigned.ipa`.

Useful options:

```sh
./scripts/ios/build_ipa.sh --help
./scripts/ios/build_ipa.sh --output dist/my-build.ipa
./scripts/ios/build_ipa.sh --assets-dir /path/to/extracted/SRB2-v2215-Full
./scripts/ios/build_ipa.sh --bundle-id com.example.srb2
```

The asset directory must contain `srb2.pk3`, `zones.pk3`, `characters.pk3`,
`music.pk3`, `models.dat`, and the `models/` directory (the official Full zip
already has this layout).

### Signed build

An unsigned IPA does not install on a stock device until it is re-signed.
To build a signed IPA directly on a Mac with an Apple Developer account and
signing certificate:

```sh
DEVELOPMENT_TEAM=ABCDE12345 \
./scripts/ios/build_ipa.sh --signed --output dist/SRB2-2.2.15-iOS-signed.ipa
```

Optional environment variables:

- `CODE_SIGN_IDENTITY` (default: `Apple Development`)
- `PROVISIONING_PROFILE_SPECIFIER`
- `IOS_ALLOW_PROVISIONING_UPDATES=1`

Xcode automatic signing must have access to the matching certificate and
provisioning profile (for example, the Mac is signed in to the developer
account in Xcode). The default bundle identifier is `org.srb2.ios`; change it
with `--bundle-id` if that identifier is not available to your team.

### Installing the unsigned IPA

Re-sign the IPA with a tool such as AltStore, Sideloadly, or Xcode's Devices
window before installing it. A free Apple ID works for local development
signing (7-day expiry); a paid developer account gives longer-lived builds.

## Controls

The touch overlay is always shown on iOS:

- **Left D-pad**: move, turn, and navigate menus (8 directions, arrow keys).
- **L / STRAFE and R / STRAFE** (above the D-pad): strafe left and right
  (Q and E keys).
- **A / JUMP**: jump in game, confirm in menus.
- **B / SPIN**: spin in game.
- **C / FIRE** (left of Spin and Jump): fire and toss rings in game
  (Right Ctrl key).
- **Start (pause icon, top right)**: pause/menu and back in menus (Escape).

On first run with a fresh config, the iOS default control scheme maps arrow
keys and WASD to forward/back/turn and Q/E to strafe left/right, so the touch
D-pad and STRAFE buttons work without changing settings. The touch buttons
send fixed events: arrow keys for the D-pad, Q and E for L/R STRAFE, Joystick
1 buttons 0 and 2 for A/JUMP and B/SPIN, Right Ctrl for C/FIRE, and Escape for
Start. If you remap those actions in the Options menu, the touch buttons keep
sending the original events, so touch play depends on the default bindings.
Physical controllers supported by SDL2's GameController API (MFi and
compatible controllers) can be used beside the touch overlay, but this has not
been tested on a device. The overlay layout is fixed; there are no on-screen
size or opacity settings.

## Technical overview

- `cmake/ios/Dependencies.cmake` builds zlib and the bundled APNG-patched
  libpng (including its ARM64 NEON sources) as static libraries, fetches and
  builds SDL2 (with `SDL2main`) and SDL2_mixer as static libraries, and creates
  the `ZLIB::ZLIB`, `PNG::PNG`, `SDL2::SDL2`, `SDL2main`, and
  `SDL2_mixer::SDL2_mixer-static` targets. It sets `HAVE_UNISTD_H` for zlib.
  `cmake/ios/compat/fp.h` provides a `<math.h>` shim because the iOS SDK has no
  `<fp.h>` header. `src/sdl/CMakeLists.txt` links the required Apple
  frameworks (UIKit, Foundation, CoreGraphics, QuartzCore, Metal, OpenGLES,
  CoreAudio, AudioToolbox, AVFoundation, CoreMotion, GameController, CoreHaptics,
  and others) to `SRB2SDL2`.
- `CMakeLists.txt` adds the `SRB2_CONFIG_IOS` option (on by default when
  `CMAKE_SYSTEM_NAME` is `iOS`) and the `SRB2_CONFIG_USE_CURL` option. On iOS
  it enables the Objective-C language (needed by SDL2) and forces
  `SRB2_CONFIG_HWRENDER=OFF`, `SRB2_CONFIG_EXECINFO=OFF`,
  `SRB2_CONFIG_USE_CURL=OFF`, and `SRB2_CONFIG_DEV_BUILD=OFF`.
- `src/CMakeLists.txt` defines `SRB2_IOS` and `NOTERMIOS` for the app target.
- `src/netcode/d_netfil.c` has `#ifdef HAVE_CURL` guards and small fallback
  stubs for `CURLPrepareFile()` and `CURLGetFile()`, so the game builds and
  runs without libcurl.
- `src/sdl/ios/` contains the iOS platform layer:
  - `i_ios.c` returns the writable app container directory (Application
    Support, via `SDL_GetPrefPath`) and the read-only `.app` resource directory
    (via `SDL_GetBasePath`).
  - `i_touch.c` draws the translucent gamepad (D-pad, A/JUMP, B/SPIN,
    C/FIRE, L/R STRAFE, and Start) with `SDL_RenderGeometry` and posts normal
    SRB2 key events (`D_PostEvent`).
  - `Info.plist.in`, `LaunchScreen.storyboard`, and `Assets.xcassets` provide
    landscape-only iPhone/iPad metadata, a launch screen, and app icons.
    `src/sdl/CMakeLists.txt` marks the storyboard and asset catalog as bundle
    resources with `MACOSX_PACKAGE_LOCATION "Resources"`, set with
    `TARGET_DIRECTORY SRB2SDL2`. CMake source file properties apply only in
    the directory that creates the target, and `SRB2SDL2` is created in
    `src/CMakeLists.txt`; without `TARGET_DIRECTORY` the files were not in
    Xcode's Copy Bundle Resources phase. Xcode compiles them into
    `LaunchScreen.storyboardc` and `Assets.car` (plus loose `AppIcon*.png`
    files) inside the `.app` bundle.
- `src/d_main.c` makes `D_Home()` return the writable app container on iOS and
  creates the `srb2` data directory on first launch.
- `src/sdl/i_system.c` finds `srb2.pk3` and the other data files inside the
  `.app` bundle instead of searching the host filesystem.
- `src/sdl/i_main.c` exports `SDL_main` for the UIKit entry point provided by
  SDL2main.
- `src/sdl/i_video.c` uses a fullscreen high-DPI window, computes a 480p logical
  resolution that matches the display aspect ratio (for example 1040x480 on a
  19.5:9 iPhone and 640x480 on a 4:3 iPad), feeds SDL finger events to the touch
  overlay, and draws the overlay after each frame.
- `src/g_input.c` adjusts the default iOS control bindings for the touch
  overlay: arrow keys for movement and turning, and Q/E for strafing. Fire
  stays on Right Ctrl.
- `assets/CMakeLists.txt` checks that the game data exists and adds the
  `SRB2_iOS_bundle_assets` target, which depends on `SRB2SDL2` and copies the
  `.pk3` files, docs, `models.dat`, and the `models/` tree into the built
  `.app` bundle.

## Saves, configuration, and add-ons

On iOS, the writable data directory is inside the app's sandbox:

```
<app container>/Library/Application Support/SRB2/SonicRoboBlast2/srb2/
```

It is created on first launch and contains `config.cfg`, save files, `logs/`,
and `addons/`. This directory persists across app updates but is removed if the
app is deleted. File sharing through the Files app is not enabled, so add-ons
must be bundled into the app or copied into the container through Xcode or
device-management tooling.

## Current limitations

- **Software renderer only.** OpenGL hardware rendering is disabled on iOS, so
  the game uses its 8-bit palette software renderer, scaled with SDL2. The
  bundled 3D models are copied into the app, but the software renderer draws
  sprites rather than MD2 models.
- **No libcurl.** The master server browser, HTTP/HTTPS add-on downloads, and
  update alerts are unavailable. Direct-IP connections use the existing UDP
  netcode; iOS asks for local network permission on first use. Online play has
  not been tested on iOS.
- **Limited touch actions.** The overlay has the D-pad, A (jump), B (spin),
  C (fire), L/R (strafe), and Start. There are no on-screen look buttons
  (Page Up and Page Down) or custom buttons, so those extra actions need a
  physical keyboard or controller.
- **Audio formats:** Ogg Vorbis, MP3, FLAC, and WAVE music are supported through
  SDL2_mixer. MOD, Opus, WavPack, MIDI, GME, and external-player codecs are
  disabled. The official `music.pk3` uses Ogg Vorbis.
- **Landscape only.** Portrait orientation is not enabled.
- **No file sharing or document picker.** Add-ons cannot be installed through
  the Files app yet.
- **Touch controls are fixed.** There is no settings menu for overlay size,
  opacity, or button layout.
- **Not yet verified on a real iPhone or iPad.** Signing, installation, audio,
  touch input in game, MFi controller input, and performance on device still
  need to be checked on hardware.

## Verification

Checked in the Linux development workspace (no Xcode or iOS SDK available):

- The official 2.2.15 asset zip was downloaded and its SHA-256 matched
  `3eda3080ab87940fca5e4dcd22b8e041dc1d9e65bfe9177bff68383e9bd58a10`.
  It contains the required `.pk3` files, `models.dat`, the `models/` tree
  (375 files), and the documentation files.
- The modified SRB2 sources configure and build on Linux (GCC, CMake, Ninja)
  with the software renderer and without libcurl. The resulting binary starts
  with the official assets under SDL2's dummy video/audio drivers and reaches
  the main game loop. Gameplay was not played.
- The iOS-only source branches were syntax-checked on Linux with GCC and
  `-DSRB2_IOS` for `i_ios.c`, `i_touch.c`, `d_main.c`, `i_system.c`,
  `i_video.c`, `i_main.c`, `g_input.c`, and `d_netfil.c`, both as-is and with
  `__APPLE__`/`__IPHONEOS__` and stub Apple platform headers supplied to
  activate the Apple-only code paths. No warnings or errors were reported.
- The tracked test `tests/ios/test_touch.c` was compiled on Linux with host
  SDL2 and the SRB2 input code, then exercised under SDL2's dummy video
  driver: 200 checks passed. Coverage includes D-pad hit testing and
  8-direction state changes; jump, spin, fire, strafe left/right, and start
  hit testing; key press/release events; repeated-finger and multi-touch
  handling (including forward + strafe left + fire at the same time);
  `I_TouchReset()` on focus loss with five held controls; the real iOS default
  bindings from `G_DefineDefaultControls()` (Right Ctrl = fire, Q/E = strafe,
  JOY1 buttons 0/2 = jump/spin); and `I_TouchGetLayout()` checks that every
  drawn and hit area stays on screen and that no two hit areas overlap at
  1040x480, 640x480, and 852x480. Offscreen overlay renders at 1040x480 and
  640x480 were also inspected for the new FIRE and STRAFE buttons.

  To run the touch test from the repository root on Linux, install the SDL2
  development files (the `sdl2` pkg-config module) and run:

  ```sh
  mkdir -p build/touch-test
  export PKG_CONFIG_PATH="$PWD/build/host-prefix/lib/pkgconfig" # if built there
  cc -std=gnu2x -O2 -ffunction-sections -fdata-sections -DSRB2_IOS \
    $(pkg-config --cflags sdl2) -Isrc/sdl -Isrc \
    tests/ios/test_touch.c src/sdl/ios/i_touch.c src/g_input.c \
    -Wl,--gc-sections $(pkg-config --libs sdl2) -lm \
    -o build/touch-test/test_touch
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/touch-test/test_touch
  ```
- The iOS dependency targets `SRB2_zlib` and `SRB2_png` from
  `cmake/ios/Dependencies.cmake` were built with a standalone CMake test
  (CMake 4.5, Linux GCC) from `libs/zlib` and `libs/libpng-src`. A test program
  linked against them reported zlib 1.3.1 and libpng 1.6.37 and resolved the
  APNG `png_set_acTL` symbol.
- `Info.plist.in` was parsed as a property list, `LaunchScreen.storyboard` as
  XML, the asset catalog `Contents.json` files as JSON, and all app icon PNGs
  were checked for the expected dimensions. `scripts/ios/build_ipa.sh` passed
  `bash -n` and `--help`, and `.github/workflows/ios-ipa.yml` was parsed as
  YAML.

Verified by GitHub Actions CI on `macos-26-intel` (Xcode 26.6, iOS 26.5 SDK):

- Workflow run [52199763411](https://github.com/chipzel6-debug/SRB2/actions/runs/52199763411)
  (commit `3f7eacb2f`) completed successfully. Its `SRB2-iOS-unsigned-ipa`
  artifact (id `18011809963`, 175,980,922 bytes, created
  2026-12-28T01:27:12Z, not expired) was downloaded without a GitHub login
  through nightly.link and inspected; see below. Before that, runs
  [52192562401](https://github.com/chipzel6-debug/SRB2/actions/runs/52192562401)
  (commit `7661d0413`) and
  [52188930578](https://github.com/chipzel6-debug/SRB2/actions/runs/52188930578)
  (commit `8b1632dd8`) also completed successfully and produced an IPA with the
  game data; the downloaded IPA from run 52192562401 had no app icon or launch
  screen. The earlier run
  [52184724675](https://github.com/chipzel6-debug/SRB2/actions/runs/52184724675)
  reached the end of `xcodebuild` with `** BUILD SUCCEEDED **`; that run shows
  AppleClang compiled and linked the arm64 app for iOS 15.0+, and only the
  missing game data check failed.
- The build script validates `Info.plist`, the executable, the `.pk3` files,
  `models.dat`, `Assets.car`, and `LaunchScreen.storyboardc` inside
  `SonicRoboBlast2.app`, and checks `models/PLAY` with a warning if it is
  absent. It then packages the IPA.
- Earlier CI runs found and fixed these build and packaging errors: zlib needed
  `HAVE_UNISTD_H`; libpng needed the `fp.h` shim; four libpng ARM64 NEON
  symbols were undefined until the three NEON C sources were added; the game
  data was not in the `.app` root until the post-build helper target was
  added; and the IPA downloaded from run 52192562401 (artifact `18009777889`)
  had no `Assets.car` or `LaunchScreen.storyboardc` because the
  `MACOSX_PACKAGE_LOCATION` source property was set outside the target's
  directory scope. Commit `3f7eacb2f` fixes that with
  `TARGET_DIRECTORY SRB2SDL2`, removes the unused loose icon copies, and makes
  the build script fail if either compiled resource is missing.

Downloaded artifact (run 52199763411, commit `3f7eacb2f`):

- The artifact zip (175,980,922 bytes, SHA-256
  `2dd09d1e921a8aaf55de700e61bcc8c377f0d3f85be08ccfdff64103edf4caf8`) passed
  `unzip -t` and holds `SRB2-iOS-unsigned.ipa` (176,089,474 bytes, SHA-256
  `19f6f7a9d0145a281e57803ffd8db8861279dfb1413c0f0c910ffec57c151216`). The
  IPA passed `unzip -t` and has 401 entries, 393 of them files (196,157,173
  bytes before compression).
- `Payload/SonicRoboBlast2.app/SonicRoboBlast2` is a Mach-O 64-bit arm64
  executable (6,321,936 bytes).
- `Info.plist` has `CFBundleIdentifier` `org.srb2.ios`, version `2.2.15`,
  `MinimumOSVersion` `15.0`, `DTSDKName` `iphoneos26.5`, `CFBundleIconName`
  `AppIcon`, `UILaunchStoryboardName` `LaunchScreen`, landscape-only
  orientations for iPhone and iPad (`UIDeviceFamily` 1 and 2), and
  `CFBundleIcons`/`CFBundleIcons~ipad` entries.
- The app icon and launch screen are compiled: `Assets.car` (1,442,296 bytes),
  `AppIcon60x60@2x.png` (120x120), `AppIcon76x76@2x~ipad.png` (152x152), and
  `LaunchScreen.storyboardc/` with its compiled nib files and `Info.plist`.
- `srb2.pk3`, `zones.pk3`, `characters.pk3`, `music.pk3`, `models.dat`, the
  documentation files, and the `models/` tree (`BOSS`, `ENMY`, `OBJE`, `PLAY`;
  375 files) are in the app root. `unzip -t` on `srb2.pk3` passed.
- There is no `_CodeSignature` directory and no embedded provisioning profile,
  so the IPA is unsigned as expected.

Not verified: code signing, installation, and running the app on iOS hardware
or the simulator; audio, touch controls in game, controllers, and online play
on device.
