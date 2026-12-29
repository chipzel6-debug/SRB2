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
- **The Xcode iOS build and IPA packaging work in CI.** The verified IPA
  build, GitHub Actions run
  [52267971792](https://github.com/chipzel6-debug/SRB2/actions/runs/52267971792)
  (commit `a7af0a237`) completed successfully at 2026-12-28T10:05:02Z. Its
  downloaded `SRB2-iOS-unsigned-ipa` artifact (id `18039918545`, 175,984,265
  bytes, created 2026-12-28T10:04:56Z) holds `SRB2-iOS-unsigned.ipa` with the
  arm64 app, the game data, the compiled app icon and launch screen, and the
  full-screen software frame fix (960x600 logical frame stretched to the
  display, patched SDL2 2.32.10, and the UIKit view-size helper).
  The latest build, GitHub Actions run
  [52408071563](https://github.com/chipzel6-debug/SRB2/actions/runs/52408071563)
  (commit `286b93c5c`), completed successfully at 2026-12-28T23:52:53Z. Its
  `SRB2-iOS-unsigned-ipa` artifact (id `18097523801`, 175,987,245 bytes,
  created 2026-12-28T23:52:46Z) holds `SRB2-iOS-unsigned.ipa` (176,095,280
  bytes, SHA-256
  `dba1e32408795070c099f07afb78f44a002bc4ed18867e69fe2cd48a118d29aa`). The
  IPA has `UIFileSharingEnabled` and `LSSupportsOpeningDocumentsInPlace` true
  in `Info.plist` (shared `Documents/addons` folder), the 16:10 aspect-fit
  screen presentation, and the hidden camera touch area. It is unsigned and
  has not been run on a real device. A copy for download is at
  `https://filebin.net/srb2-ios-286b93c5c2/SRB2-iOS-unsigned.ipa` (direct
  download; expires 2027-01-03; downloaded again and matched the CI IPA byte
  for byte). The temporary `https://temp.sh/rGdAt/SRB2-iOS-unsigned.ipa` copy
  of the previous build returned HTTP 500 when checked at 2026-12-28 23:54
  UTC. The previous build, GitHub Actions run
  [52368856305](https://github.com/chipzel6-debug/SRB2/actions/runs/52368856305)
  (commit `aa4ed5345`), completed successfully at 2026-12-28T19:59:11Z. Its
  `SRB2-iOS-unsigned-ipa` artifact (id `18081918496`, 175,986,595 bytes,
  created 2026-12-28T19:59:07Z) holds `SRB2-iOS-unsigned.ipa` (176,094,292
  bytes, SHA-256
  `b5fe4d40afcc3a414c0576e33fdc50ee5ef0595d1fe8b5ca45065f4c11ddd4dd`) with
  `UIDesignRequiresCompatibility` true in `Info.plist`, the full landscape
  window and view fitting helper, the Twin Stick controls with the right-side
  camera stick below the pause button, and the keyboard popup fix.
  Earlier successful runs
  [52245846340](https://github.com/chipzel6-debug/SRB2/actions/runs/52245846340)
  (commit `dc3530980`),
  [52232656032](https://github.com/chipzel6-debug/SRB2/actions/runs/52232656032)
  (commit `48a047d98`),
  [52229721343](https://github.com/chipzel6-debug/SRB2/actions/runs/52229721343)
  (commit `d0d8e41a2`),
  [52226788157](https://github.com/chipzel6-debug/SRB2/actions/runs/52226788157)
  (commit `b5cfcdbd8`),
  [52218046783](https://github.com/chipzel6-debug/SRB2/actions/runs/52218046783)
  (commit `4aedae647`),
  [52207814814](https://github.com/chipzel6-debug/SRB2/actions/runs/52207814814)
  (commit `4864e289f`),
  [52199763411](https://github.com/chipzel6-debug/SRB2/actions/runs/52199763411)
  (commit `3f7eacb2f`),
  [52192562401](https://github.com/chipzel6-debug/SRB2/actions/runs/52192562401)
  (commit `7661d0413`), and
  [52188930578](https://github.com/chipzel6-debug/SRB2/actions/runs/52188930578)
  (commit `8b1632dd8`) built `SonicRoboBlast2.app` for arm64 with Xcode 26.6 and
  the iOS 26.5 SDK. The downloaded IPA from run 52192562401 had no app icon or
  launch screen; the build from run 52199763411 used a 640x200 logical
  resolution that did not fill the screen; run 52207814814 changed the logical
  resolution to 1040x480 on iPhone 13, but the user reported that the game
  content still appeared in the top-left corner of the screen.
- The user is on an iPhone 13 with iOS 26. They reported that the earlier IPA
  from run 52199763411 worked after re-signing, except that the screen did not
  fill the display, and that after run 52245846340 the game image was back in
  the top-left area. A macOS simulator run of the real game (run
  [52263998496](https://github.com/chipzel6-debug/SRB2/actions/runs/52263998496),
  iPhone 13 with iOS 26.5) showed the cause: SDL and the touch overlay filled
  the display, but SRB2 draws its 320x200 base UI and intro art at an integer
  scale (`vid.dup`) centered in the framebuffer. At 1040x480 that scale is 2,
  so the base screen was only 640x400 in the center of the framebuffer and the
  intro picture sat in the top-left of that smaller area with black around it.
  Commit `a7af0a237` changes the iOS logical size to 960x600 (exactly 3x the
  320x200 base screen) so the base UI fills the framebuffer, stretches that
  frame across the whole display in the present path, and draws the touch
  overlay in a screen-aspect coordinate space so the controls stay round and
  reach the screen edges. The earlier SDL2/UIKit changes from commit
  `dc3530980` (patched SDL2 2.32.10 in
  `cmake/ios/patches/sdl2-uikit-orientation.patch` and the UIKit view-size
  helper in `src/sdl/ios/i_ios_uikit.m`) are kept. The new IPA from run
  52267971792 includes all of these changes. It is unsigned and has not been
  installed or run on a real device yet. Signing, installation, on-screen fit
  on a real iPhone, audio, touch input in game, controllers, and online play
  on a device are not verified by the project; see
  [Verification](#verification).
- After using the run 52267971792 IPA, the user reported on an iPhone 13 with
  iOS 26 that the game worked better, but that the screen filled the display
  only after enabling a "compatibility mode" option in their signing tool,
  that the camera turned by itself when the left joystick moved the player,
  that they wanted a separate camera joystick on the right side below the
  pause button, and that SRB2 sometimes opened the on-screen keyboard when
  starting a new save game. The compatibility option is understood as the
  signer setting `UIDesignRequiresCompatibility` to true (in Feather this is
  the "Disable Liquid Glass" experiment), so commit `aa4ed5345` sets that key
  in `Info.plist.in` and also forces the full landscape UIWindow and SDL view
  size on iPhone. The same commit adds the right camera stick, switches the
  iOS default play style to Twin Stick (Old Analog) with a one-time config
  migration, and limits the on-screen keyboard to real text-entry fields.
- After using the run 52368856305 IPA, the user reported on an iPhone 13 with
  iOS 26 that the screen worked perfectly, and asked for add-ons support with
  an `addons` folder like the PC version, a screen that is less wide, a hidden
  camera joystick that still works when the area is touched, and 3D model
  support if possible. Commit `286b93c5c` adds the shared `Documents/addons`
  folder (shown in the Files app and Finder), makes the Add-ons menu open
  Documents by default, fits the 960x600 frame inside the display with its
  16:10 aspect and black side bars, and stops drawing the camera stick while
  keeping its touch area. 3D models are not added because they need the
  OpenGL renderer, which the iOS port does not build.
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

- **Left stick** (bottom left): move the player relative to the camera
  (arrow up/down, Q/E strafe). The player faces the way they move and the
  camera does not turn by itself. In menus it sends arrow keys.
- **Camera touch area** (invisible, right side, below the pause button): touch
  and drag the empty screen area where the camera stick was shown before to
  turn the camera left/right (arrow keys) and tilt it up/down (Page Up/Page
  Down). Letting go up or down levels the view with a short Center View (End)
  pulse; the horizontal direction stays where it was set. In menus it sends
  arrow keys. No button is drawn for this area; the whole area still works.
- **L / STRAFE and R / STRAFE** (above the left stick): strafe left and right
  (Q and E keys) during gameplay.
- **A / JUMP**: jump in game, confirm in menus.
- **B / SPIN**: spin in game.
- **C / FIRE** (left of Spin and Jump): fire and toss rings in game
  (Right Ctrl key).
- **Start (pause icon, top right)**: pause/menu and back in menus (Escape).

The iOS port uses the Old Analog play style, named **Twin Stick** in the iOS
Playstyle menu: the left stick moves relative to the camera and only the
camera touch area turns the camera. When this build first loads an older iOS
`config.cfg` that uses Automatic (configanalog On and directionchar not
Camera, where the camera turns with the player), it switches that config once
to Twin Stick with the hidden saved `ios_twinstick` cvar. The Options -> Player
1 Controls -> Playstyle menu on iOS has four choices: Strafe, Manual,
Automatic, and Twin Stick. A style the player picks later is kept.

The touch controls send the normal default bindings: arrow keys for the left
stick (up/down, plus left/right in menus), Q/E for left-stick strafing and the
STRAFE buttons, arrow left/right and Page Up/Page Down for the camera touch
area, End for Center View, Joystick 1 buttons 0 and 2 for A/JUMP and B/SPIN, Right
Ctrl for C/FIRE, and Escape for Start. In gameplay without analog movement (2D
levels, or the Strafe, Manual, and Automatic play styles) the left stick's
left/right sends turn arrows instead of strafing, and the STRAFE buttons still
send Q/E. WASD is kept as a second binding for physical keyboards. If you
remap those actions in the Options menu, the touch controls keep sending the
original events, so touch play depends on the default bindings. Physical
controllers supported by SDL2's GameController API (MFi and compatible
controllers) can be used beside the touch overlay, but this has not been
tested on a device. The overlay layout is fixed; there are no on-screen size
or opacity settings.

## Technical overview

- `cmake/ios/Dependencies.cmake` builds zlib and the bundled APNG-patched
  libpng (including its ARM64 NEON sources) as static libraries, fetches and
  builds SDL2 (with `SDL2main`) and SDL2_mixer as static libraries, and creates
  the `ZLIB::ZLIB`, `PNG::PNG`, `SDL2::SDL2`, `SDL2main`, and
  `SDL2_mixer::SDL2_mixer-static` targets. It sets `HAVE_UNISTD_H` for zlib.
  `cmake/ios/compat/fp.h` provides a `<math.h>` shim because the iOS SDK has no
  `<fp.h>` header. After fetching SDL2, it applies
  `cmake/ios/patches/sdl2-uikit-orientation.patch` to the SDL2 source tree
  (idempotently, so restored build caches keep working). The patch replaces
  `statusBarOrientation` use with `UIKit_GetInterfaceOrientation()` (the active
  `UIWindowScene.effectiveGeometry.interfaceOrientation` on iOS 16+, with a
  `statusBarOrientation` fallback), stops swapping the view frame on iOS 13+
  (`UIKit_ComputeViewFrame` now returns the UIWindow bounds as-is), always
  posts `SDL_WINDOWEVENT_SIZE_CHANGED` from `viewDidLayoutSubviews` when the
  view size is unchanged so the renderer recomputes its viewport, and falls
  back to the Info.plist supported orientations when the interface orientation
  is unknown.
  `src/sdl/CMakeLists.txt` links the required Apple frameworks (UIKit,
  Foundation, CoreGraphics, QuartzCore, Metal, OpenGLES, CoreAudio,
  AudioToolbox, AVFoundation, CoreMotion, GameController, CoreHaptics, and
  others) to `SRB2SDL2`.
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
    (via `SDL_GetBasePath`). It also returns the game's logical frame size:
    a fixed 960x600, exactly 3x the 320x200 base screen, so SRB2's integer
    base UI scale fills the whole framebuffer. `I_IOSGetPresentRect()` fits
    that frame inside an output rectangle with the frame's aspect ratio and
    centers it, so the picture is not stretched on displays that are wider or
    taller than 16:10.
  - `i_ios_uikit.m` and `i_ios_uikit.h` provide
    `I_IOSGetDocumentsDir()` (the app's shared Documents folder, using
    `NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, ...)`),
    `I_IOSGetAddonsDir()` (`Documents/addons`), and
    `I_IOSFitWindowToDisplay(SDL_Window *)`. It installs a `setFrame:` hook on
    SDL's UIKit view class and a `layoutSubviews` hook on SDL's UIWindow class.
    On iPhone every app window fills the display, so the helper makes the
    window and SDL view use the full display size in landscape (long side by
    short side, from `UIScreen` and `UIWindowScene` bounds), even if UIKit
    still holds the portrait size from launch. On iPad a window is resized only
    when its size already matches the full display, so Split View windows stay
    as they are. The view origin is kept for the on-screen keyboard offset. It
    is called at startup, when the window is shown, resized, or laid out, and
    when the app returns to the foreground. It never requests orientation
    changes.
  - `i_touch.c` draws the translucent gamepad (left move stick, A/JUMP,
    B/SPIN, C/FIRE, L/R STRAFE, and Start) with `SDL_RenderGeometry` and posts
    normal SRB2 key events (`D_PostEvent`). The right camera touch area below
    the pause button is not drawn but has the same hit testing and controls as
    before. The held keys are derived from all active fingers and both
    sticks each time input changes, so a shared key such as Q/E stays held
    until both the stick and the button release. `I_TouchSetGameplay()` from
    `I_GetEvent()` switches between menu arrows and gameplay controls and drops
    held sticks when the mode changes. In Old Analog/Twin Stick gameplay the
    left stick sends up/down arrows and Q/E strafe, and the camera touch area
    sends left/right arrows and Page Up/Page Down, with a short End pulse to
    level the view when the vertical tilt is released.
  - `Info.plist.in`, `LaunchScreen.storyboard`, and `Assets.xcassets` provide
    landscape-only iPhone/iPad metadata, a launch screen, and app icons.
    `Info.plist.in` sets `UIDesignRequiresCompatibility` to true so the app
    runs in the pre-iOS 26 UIKit compatibility mode (the same result as the
    "Disable Liquid Glass" option in some signers) and avoids iOS 26 window
    sizing changes. It also sets `UIFileSharingEnabled` and
    `LSSupportsOpeningDocumentsInPlace`, which show the app's Documents
    folder in the Files app and Finder.
    `src/sdl/CMakeLists.txt` marks the storyboard and asset catalog as bundle
    resources with `MACOSX_PACKAGE_LOCATION "Resources"`, set with
    `TARGET_DIRECTORY SRB2SDL2`. CMake source file properties apply only in
    the directory that creates the target, and `SRB2SDL2` is created in
    `src/CMakeLists.txt`; without `TARGET_DIRECTORY` the files were not in
    Xcode's Copy Bundle Resources phase. Xcode compiles them into
    `LaunchScreen.storyboardc` and `Assets.car` (plus loose `AppIcon*.png`
    files) inside the `.app` bundle.
- `src/d_main.c` makes `D_Home()` return the writable app container on iOS and
  creates the `srb2` data directory and the shared `Documents/addons` folder on
  first launch. On iOS, `D_IsPathAllowed()` also allows add-on files under the
  Documents folder, so the Add-ons menu can load mods from `Documents/addons`.
- `src/sdl/i_system.c` finds `srb2.pk3` and the other data files inside the
  `.app` bundle instead of searching the host filesystem.
- `src/sdl/i_main.c` exports `SDL_main` for the UIKit entry point provided by
  SDL2main.
- `src/sdl/i_video.c` uses a fullscreen high-DPI window and the logical frame
  size from `I_IOSGetLogicalScreenSize()` (960x600, or 3x the 320x200 base
  screen). Before commit `4864e289f`, the iOS code used `BASEVIDHEIGHT` (200)
  as the screen height, so it rendered a 640x200, 3.2:1 game strip with black
  bars above and below. `Impl_IOSPresentFrame()` clears the output to black,
  fits the software frame inside the display with `I_IOSGetPresentRect()` and
  `SDL_RenderCopy()` (keeping the 16:10 aspect and centering it), then draws
  the touch overlay after each frame. On iPhone 13 (2532x1170 pixels) the
  picture is 1872x1170 with 330-pixel black bars on the left and right, so the
  screen is less wide instead of stretched. The touch overlay and finger events
  use `Impl_IOSGetTouchSize()`: a logical size with the output aspect ratio and
  height 600, so the controls stay round and reach the screen edges. When the
  output size changes, the next frame fits the new size. On iOS it also calls `I_IOSFitWindowToDisplay(window)` at graphics
  startup, on window shown/resized/size-changed events, and when the app
  enters the foreground.
- `src/g_input.c` adjusts the default iOS control bindings for the touch
  overlay: arrow keys for movement and turning, Q/E for strafing, Page Up/Page
  Down for camera tilt, End for Center View, and Right Ctrl for fire. WASD is
  kept as a second binding.
- `src/m_menu.h` and `src/m_menu.c` add an `IT_TEXTINPUT` status flag. The
  on-screen keyboard is enabled only for `IT_CV_STRING` items and
  `IT_KEYHANDLER` items with this flag (server address and the multiplayer
  player name), and `M_ClearMenus()` turns it off when menus close. Save-slot,
  character-select, add-on search, and other key-handler menus do not open the
  keyboard; a physical keyboard can still type into the add-on search box. On
  iOS the Add-ons menu (Main Menu or Pause Menu) starts in the Documents folder
  (labelled "Add-ons" in the header) and creates `Documents/addons` again if it
  is missing. The Playstyle menu has a selectable fourth choice, Twin Stick.
- `src/g_game.c`, `src/m_misc.c`, and `src/netcode/d_netcmd.c` set the iOS
  default play style to Twin Stick (directionchar Camera, configanalog On) and
  add a hidden saved `ios_twinstick` cvar. On the first config load with an
  older config that uses Automatic (configanalog On and directionchar not
  Camera), the config is switched once to Twin Stick and the cvar is set to 1.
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
and a private `addons/` folder. This directory persists across app updates but
is removed if the app is deleted.

The app also shares its Documents folder. With `UIFileSharingEnabled` and
`LSSupportsOpeningDocumentsInPlace` in `Info.plist`, the folder appears in the
Files app under **On My iPhone > Sonic Robo Blast 2** (and in Finder's file
sharing list on macOS). The iOS port creates `Documents/addons` on first launch,
like the `addons` folder of the PC version. To install and run a mod:

1. Copy the mod file (`.pk3`, `.wad`, `.soc`, `.lua`) or add-on folder into
   **On My iPhone > Sonic Robo Blast 2 > addons**. You can also use the Files
   app share sheet or a file manager that supports app folders.
2. In SRB2, open **Main Menu > Addons** or **Pause Menu > Add-ons...**.
3. The Add-ons menu starts in the shared Documents folder, with the header
   `Add-ons folder /addons/`. Select `addons`, then the mod file.

Add-on Options > **Location** sets where the Add-ons menu starts:

- **Default** opens the Documents folder on iOS, so the shared `addons` folder
  is one click away.
- **HOME** opens the private `srb2/addons` folder inside the app container.
- **SRB2** opens the app bundle (read-only).
- **CUSTOM** opens the folder typed in Custom Folder.

The add-on search box does not open the on-screen keyboard when you enter the
Add-ons menu; a physical keyboard can still type into it. The on-screen
keyboard still opens for text fields such as the server address, player name,
and custom folder. Add-ons load through the normal SRB2 add-on system; mods
that need downloads through libcurl are not available (see below).

## Current limitations

- **Software renderer only; 3D models are not available.** OpenGL hardware
  rendering is disabled on iOS, so the game uses its 8-bit palette software
  renderer, scaled with SDL2. The bundled 3D models (`models.dat` and
  `models/`) are copied into the app, but SRB2 draws MD2/MD3 models only with
  the OpenGL hardware renderer; the software renderer always draws sprites.
  Enabling 3D models needs a new OpenGL ES renderer for iOS, which is not part
  of this build.
- **No libcurl.** The master server browser, HTTP/HTTPS add-on downloads, and
  update alerts are unavailable. Direct-IP connections use the existing UDP
  netcode; iOS asks for local network permission on first use. Online play has
  not been tested on iOS.
- **Limited touch actions.** The overlay has the left move stick, the hidden
  right camera touch area, A (jump), B (spin), C (fire), L/R (strafe), and
  Start. There are no custom buttons, so other actions need a physical keyboard
  or controller. In 2D levels the left stick turns like the arrow keys and the
  STRAFE buttons still strafe.
- **Audio formats:** Ogg Vorbis, MP3, FLAC, and WAVE music are supported through
  SDL2_mixer. MOD, Opus, WavPack, MIDI, GME, and external-player codecs are
  disabled. The official `music.pk3` uses Ogg Vorbis.
- **Landscape only.** Portrait orientation is not enabled.
- **Touch controls are fixed.** There is no settings menu for overlay size,
  opacity, or button layout.
- **The latest build is not yet verified on a real iPhone or iPad.** The user
  reported that the IPA from run 52368856305 worked on an iPhone 13 with iOS
  26, that the screen worked perfectly, and asked for add-ons support, a less
  wide screen, a hidden camera joystick, and 3D models if possible. Run
  52408071563 adds the shared `Documents/addons` folder and Files app access,
  16:10 aspect-fit presentation, and the hidden camera touch area. 3D models
  stay off because they need the OpenGL renderer. The Files app folder and
  add-on loading, the black side bars, the hidden camera touch area, the
  Add-ons menu layout, signing, installation, audio, MFi controller input, and
  performance still need to be checked on a device.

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
  For the screen-fit, twin-stick, and keyboard changes, the Linux host build
  was rebuilt and `m_menu.c`, `g_game.c`, `m_misc.c`, `d_netcmd.c`,
  `sdl/i_video.c`, and `g_input.c` were syntax-checked again with `-DSRB2_IOS`
  with no warnings or errors. For commit `286b93c5c` (add-ons folder, aspect-fit
  screen, hidden camera touch area), the Linux host build was rebuilt and
  `m_menu.c`, `d_main.c`, `sdl/i_video.c`, `sdl/ios/i_touch.c`, and
  `sdl/ios/i_ios.c` were syntax-checked with `-DSRB2_IOS` with no warnings or
  errors. With the official assets, `srb2host +addfile zones.pk3 +quit` exited
  0 after the `D_IsPathAllowed()` fix. `Info.plist.in` was parsed as a property
  list and has `UIFileSharingEnabled` and `LSSupportsOpeningDocumentsInPlace`
  true. The Objective-C helpers (`i_ios_uikit.m`) are compiled in CI only.
- The tracked test `tests/ios/test_touch.c` was compiled on Linux with host
  SDL2 and the SRB2 input code, then exercised under SDL2's dummy video
  driver: 356 checks passed, including the new aspect-fit and hidden camera
  checks. Coverage includes the logical frame size
  (`I_IOSGetLogicalScreenSize()` gives 960x600 for 844x390 points, 1170x2532
  pixels, 16:9, 4:3, and the invalid-size fallback; 960x600 is an exact
  multiple of 320x200); the present rectangle (`I_IOSGetPresentRect()`: iPhone
  13 2532x1170 gives 1872x1170 at (330,0) with 330-pixel side bars and the
  exact 16:10 aspect; 1280x800 fills; 1920x1080 gives 1728x1080 at (96,0);
  2048x1536 gives 2048x1280 at (0,128) with top and bottom bars; centered;
  invalid sizes give an empty rectangle; NULL pointers are accepted); layout
  checks for 8 controls (move stick, camera touch area, jump, spin, fire,
  strafe left/right, start) at 960x600, 1298x600 (iPhone 13 touch aspect),
  800x600 (4:3 limit), and 1440x600 (2.4:1 limit): every drawn and hit area is
  on screen, no two hit areas overlap, and the camera touch area is on the
  right half directly below the pause button with a small hit-area gap;
  twin-stick gameplay (left stick up/down/left/right sends arrow up/down and
  Q/E; camera touch area sends arrow left/right, Page Up/Page Down, a
  three-frame End pulse on vertical release, and no pulse on horizontal
  release); shared Q/E hold and release from the stick and the STRAFE
  buttons in both orders; digital gameplay mapping (left stick turns with
  arrows, STRAFE buttons still send Q/E); menu arrow keys from both touch
  areas, ignored STRAFE buttons in menus, and mode switches that drop held
  sticks and end pulses; jump, spin, fire, strafe, start, dead zones, repeated
  fingers, multi-touch (move + camera + jump + fire, move + strafe + fire),
  the real iOS default bindings from `G_DefineDefaultControls()`, and
  `I_TouchReset()` on focus loss. The hidden camera test renders the overlay
  over a solid color at 960x600 and 1298x600 and checks that the camera center,
  base plate, arrow, label, and knob pixels are not drawn both when idle and
  while held, while the move stick is still drawn. Offscreen overlay renders
  at 960x600 (idle, active) and 1298x600 (active) were inspected: the camera
  stick is not drawn, and selected directions show highlighted arrows and
  knobs.
- The real iOS build was run in the iPhone 13 iOS 26.5 simulator (run
  [52271133628](https://github.com/chipzel6-debug/SRB2/actions/runs/52271133628),
  commit `1a41e2087`, Intel simulator). Four screenshots (`launch.png` to
  `launch4.png`) show the intro frame across the full display width: the Earth,
  satellite, Sonic, and the intro text span the whole screen, with no black
  side bars, and the touch controls stay round at the screen edges. The
  title screen, main menu, gameplay, and real hardware were not tested.

  To run the touch test from the repository root on Linux, install the SDL2
  development files (the `sdl2` pkg-config module) and run:

  ```sh
  mkdir -p build/touch-test
  export PKG_CONFIG_PATH="$PWD/build/host-prefix/lib/pkgconfig" # if built there
  cc -std=gnu2x -O2 -ffunction-sections -fdata-sections -DSRB2_IOS \
    $(pkg-config --cflags sdl2) -Isrc/sdl -Isrc \
    tests/ios/test_touch.c src/sdl/ios/i_touch.c src/sdl/ios/i_ios.c \
    src/g_input.c -Wl,--gc-sections $(pkg-config --libs sdl2) -lm \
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
- For commit `dc3530980`, the touch test was rebuilt and passed again on Linux
  with host SDL2 (`ALL TESTS PASSED`), `i_video.c` syntax-checked with
  `-DSRB2_IOS` through the changed code (the only errors were unrelated missing
  host types in later existing code, so the lines after line 2141 were not
  checked), and
  `cmake/ios/patches/sdl2-uikit-orientation.patch` was checked with
  `git apply --reverse --check` on the patched SDL2 tree and
  `patch -p1 --dry-run` on a clean SDL2 2.32.10 tree. The Objective-C UIKit
  helper and SDL2 patch compile in CI only; they were not compiled locally.

Verified by GitHub Actions CI on `macos-26-intel` (Xcode 26.6, iOS 26.5 SDK):

- The latest workflow run
  [52408071563](https://github.com/chipzel6-debug/SRB2/actions/runs/52408071563)
  (commit `286b93c5c`) completed successfully at 2026-12-28T23:52:53Z. The job
  started at 23:25:36Z, the `Build IPA` step ran from 23:26:47Z to 23:52:32Z,
  and the `Upload IPA` step succeeded at 23:52:46Z. Its
  `SRB2-iOS-unsigned-ipa` artifact (id `18097523801`, 175,987,245 bytes,
  created 2026-12-28T23:52:46Z) was downloaded through nightly.link; see the
  latest downloaded artifact section below. The build compiled the new
  `i_ios_uikit.m` documents helpers and the menu, touch, and video changes
  with the iOS 26.5 SDK; the app was not run in a simulator or on a device for
  this build.
- The previous workflow run
  [52368856305](https://github.com/chipzel6-debug/SRB2/actions/runs/52368856305)
  (commit `aa4ed5345`) completed successfully at 2026-12-28T19:59:11Z. The job
  started at 19:39:05Z after a queue from 19:28:56Z and finished at 19:59:11Z.
  Its `SRB2-iOS-unsigned-ipa` artifact (id `18081918496`, 175,986,595 bytes,
  created 2026-12-28T19:59:07Z) was downloaded through nightly.link; see the
  previous downloaded artifact section below. The build compiled the rewritten
  `i_ios_uikit.m`, `i_touch.c`, and the menu and game changes with the iOS
  26.5 SDK; the app was not run in a simulator or on a device for this build.
- The previous workflow run
  [52245846340](https://github.com/chipzel6-debug/SRB2/actions/runs/52245846340)
  (commit `dc3530980`) completed successfully at 2026-12-28T07:32:56Z with the
  strict workflow (the IPA step fails the job if `dist/*.ipa` is missing). Its
  build step ran from 07:14:08Z to 07:32:28Z. Its `SRB2-iOS-unsigned-ipa`
  artifact (id `18031440931`, 175,983,720 bytes, created
  2026-12-28T07:32:44Z) was downloaded through nightly.link. The arm64
  executable (6,323,488 bytes) contains the `_I_IOSFitWindowToDisplay`,
  `_I_IOSSetViewFrame`, `_UIKit_GetConfiguredOrientations`,
  `_UIKit_GetInterfaceOrientation`, `_UIKit_ComputeViewFrame`,
  `_UIKit_IsDisplayLandscape`, and `_I_IOSGetLogicalScreenSize` symbols. No
  build-log artifact was uploaded because that step is skipped when the build
  succeeds; the build step itself succeeded. The previous workflow run
  [52232656032](https://github.com/chipzel6-debug/SRB2/actions/runs/52232656032)
  (commit `48a047d98`) completed successfully at 2026-12-28T06:00:21Z; its
  artifact id was `18025543651` (175,983,887 bytes). The earlier run
  [52229721343](https://github.com/chipzel6-debug/SRB2/actions/runs/52229721343)
  (commit `d0d8e41a2`) uploaded its build log (`ios-build-log`, id
  `18024511997`, 52,719 bytes), which ends with `** BUILD SUCCEEDED **` (6,280
  lines) and shows AppleClang compiling `src/sdl/ios/i_ios_uikit.m` (target
  `SRB2SDL2`) and the patched `SDL_uikitvideo.m`, `SDL_uikitmodes.m`, and
  `SDL_uikitappdelegate.m` with no warnings from the new code. That log is from
  the earlier version of the orientation patch, before the helper rewrite and
  the viewport changes in `dc3530980`. A temporary simulator test app was set
  up during development, but its configure step did not finish and the app was
  never launched, so the new layout was not observed in a simulator.
- Workflow run [52207814814](https://github.com/chipzel6-debug/SRB2/actions/runs/52207814814)
  (commit `4864e289f`) completed successfully at 2026-12-28T02:32:12Z. Its
  `SRB2-iOS-unsigned-ipa` artifact (id `18015578223`, 175,981,149 bytes,
  created 2026-12-28T02:32:07Z, not expired) was downloaded without a GitHub
  login through nightly.link and inspected; see below. Before that, run
  [52199763411](https://github.com/chipzel6-debug/SRB2/actions/runs/52199763411)
  (commit `3f7eacb2f`) also completed successfully and produced the first IPA
  with the app icon and launch screen; its artifact id was `18011809963`
  (175,980,922 bytes). Runs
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

Downloaded artifact (run 52408071563, commit `286b93c5c`):

- The artifact zip (175,987,245 bytes, SHA-256
  `368556db2442acd32f884d488772824e4fc29320b1904c6316be762bd4815184`) passed
  `unzip -t` and holds `SRB2-iOS-unsigned.ipa` (176,095,280 bytes, SHA-256
  `dba1e32408795070c099f07afb78f44a002bc4ed18867e69fe2cd48a118d29aa`). The
  IPA passed `unzip -t` and has 401 entries (196,176,101 bytes before
  compression). The arm64 executable is 6,340,752 bytes (SHA-256
  `a6698b3e1de79da31fcda4d13969fd0b82f03c097ba710f26134884085278a82`), 200
  bytes larger than the binary from run 52368856305. It contains the symbols
  `_I_IOSGetDocumentsDir`, `_I_IOSGetAddonsDir`, `_I_IOSGetPresentRect`,
  `_NSSearchPathForDirectoriesInDomains`, and the Objective-C selector
  `getFileSystemRepresentation:maxLength:`.
- `Info.plist` has `CFBundleIdentifier` `org.srb2.ios`, version `2.2.15`,
  `MinimumOSVersion` `15.0`, `DTSDKName` `iphoneos26.5`, `CFBundleIconName`
  `AppIcon`, `UILaunchStoryboardName` `LaunchScreen`, `UIRequiresFullScreen`
  true, `UIDesignRequiresCompatibility` true, `UIFileSharingEnabled` true, and
  `LSSupportsOpeningDocumentsInPlace` true (the last two are new in this
  build), landscape-only orientations for iPhone and iPad, `UIDeviceFamily` 1
  and 2, and no `UIApplicationSceneManifest`. `Assets.car`, the app icons,
  `LaunchScreen.storyboardc`, the `.pk3` files, `models.dat`, and the
  `models/` tree (375 files, including `models/PLAY`) are in the app root.
  `srb2.pk3` passed `unzip -t`. There is no `_CodeSignature` directory and no
  embedded provisioning profile, so the IPA is unsigned as expected.
- The IPA uploaded to
  `https://filebin.net/srb2-ios-286b93c5c2/SRB2-iOS-unsigned.ipa` was
  downloaded again with a plain request: the server returned
  `application/zip`, 176,095,280 bytes, and the file matched the CI IPA byte
  for byte (SHA-256
  `dba1e32408795070c099f07afb78f44a002bc4ed18867e69fe2cd48a118d29aa`). With an
  iPhone Safari user agent, Filebin returns a short "Please read" page with a
  download link to the file. A copy was also uploaded to
  `https://gofile.io/d/Nzz9WWky` (not re-downloaded).

Downloaded artifact (run 52368856305, commit `aa4ed5345`):

- The artifact zip (175,986,595 bytes, SHA-256
  `040c84b2f6b1f05b243e0a40debff0fc697591a331ff07fba3c26fce4cb2c99b`) passed
  `unzip -t` and holds `SRB2-iOS-unsigned.ipa` (176,094,292 bytes, SHA-256
  `b5fe4d40afcc3a414c0576e33fdc50ee5ef0595d1fe8b5ca45065f4c11ddd4dd`). The
  IPA passed `unzip -t` and has 401 entries (393 files and 8 directories,
  196,175,828 bytes before compression). The arm64 executable is 6,340,552
  bytes (SHA-256
  `a0f1eef22b4e20a1f37e9db321beac9fa188e3dc2991fdedb62d687525d3aef5`), 560
  bytes larger than the binary from run 52267971792. It contains the
  `I_IOSFitWindowToDisplay`, `I_IOSWindowLayoutSubviews`, `I_TouchSetGameplay`,
  and `I_TouchUpdate` names and the strings `ios_twinstick`, `Twin Stick`,
  and `Twin Stick, made for touchscreens.`
- `Info.plist` has `CFBundleIdentifier` `org.srb2.ios`, version `2.2.15`,
  `MinimumOSVersion` `15.0`, `DTSDKName` `iphoneos26.5`, `CFBundleIconName`
  `AppIcon`, `UILaunchStoryboardName` `LaunchScreen`, `UIRequiresFullScreen`
  true, `UIDesignRequiresCompatibility` true (new in this build),
  landscape-only orientations for iPhone and iPad, `UIDeviceFamily` 1 and 2,
  and no `UIApplicationSceneManifest`. `Assets.car`, the app icons,
  `LaunchScreen.storyboardc`, the `.pk3` files, `models.dat`, and the
  `models/` tree are in the app root. `srb2.pk3` passed `unzip -t`. There is
  no `_CodeSignature` directory and no embedded provisioning profile, so the
  IPA is unsigned as expected.
- The IPA uploaded to `https://temp.sh/rGdAt/SRB2-iOS-unsigned.ipa` was
  downloaded again with an iPhone Safari user agent and a POST request (the
  download button uses POST): the server returned `application/x-ios-app`,
  176,094,292 bytes, and the file matched the CI IPA byte for byte.

Downloaded artifact (run 52267971792, commit `a7af0a237`):

- The artifact zip (175,984,265 bytes, SHA-256
  `c16699e2e86364fb2eb4cc6d81370b52b34c7e532941da4755ca2d50136c01ee`) passed
  `unzip -t` and holds `SRB2-iOS-unsigned.ipa` (176,092,545 bytes, SHA-256
  `a5f1cabd8c6d5d7201427383f4bb2dfa46f82039e47b8dfbfe50712204b21c6c`). The
  IPA passed `unzip -t` and has 401 entries (393 files and 8 directories,
  196,175,229 bytes before compression). The arm64 executable is 6,339,992
  bytes (SHA-256
  `71bc6c359b680e29fb7805451fed6c018dbf1595166fe83da06df6f91d57d2ad`), 16,504
  bytes larger than the binary from run 52245846340 because it includes the
  full-screen present path and touch overlay sizing.
- `Info.plist` has `CFBundleIdentifier` `org.srb2.ios`, version `2.2.15`,
  `MinimumOSVersion` `15.0`, `DTSDKName` `iphoneos26.5`, `CFBundleIconName`
  `AppIcon`, `UILaunchStoryboardName` `LaunchScreen`, `UIRequiresFullScreen`
  true, landscape-only orientations for iPhone and iPad, `UIDeviceFamily` 1
  and 2, and no `UIApplicationSceneManifest`. `Assets.car`, the app icons,
  `LaunchScreen.storyboardc`, the `.pk3` files, `models.dat`, and the
  `models/` tree are in the app root. `srb2.pk3` passed `unzip -t`. There is
  no `_CodeSignature` directory and no embedded provisioning profile, so the
  IPA is unsigned as expected.

Previous downloaded artifact (run 52245846340, commit `dc3530980`):

- The artifact zip (175,983,720 bytes, SHA-256
  `10de258a20aebd33d8c47fe265a47c8ee9449cdb89cff52f5a4c6bcc511587c8`) passed
  `unzip -t` and holds `SRB2-iOS-unsigned.ipa` (176,091,849 bytes, SHA-256
  `2bd21b2949bc5d0ca11c2c0cf5517429ab746e83b39654b624b4ba74295e7aad`). The
  IPA passed `unzip -t` and has 401 entries (393 files and 8 directories). The
  arm64 executable is 6,323,488 bytes (SHA-256
  `a81d294736fda7fb6d67a0f299e2f750e1cd6f8cd455b45d6c963316e404e1f5`), 16,464
  bytes smaller than the binary from run 52232656032 because the UIKit helper
  no longer contains the window/geometry fitting code.
- `Info.plist` has `CFBundleIdentifier` `org.srb2.ios`, version `2.2.15`,
  `MinimumOSVersion` `15.0`, `DTSDKName` `iphoneos26.5`, `CFBundleIconName`
  `AppIcon`, `UILaunchStoryboardName` `LaunchScreen`, `UIRequiresFullScreen`
  true, landscape-only orientations for iPhone and iPad, `UIDeviceFamily` 1
  and 2, and no `UIApplicationSceneManifest`. `Assets.car`, the app icons,
  `LaunchScreen.storyboardc`, the `.pk3` files, `models.dat`, and the
  `models/` tree are in the app root. `srb2.pk3` passed `unzip -t`. There is
  no `_CodeSignature` directory and no embedded provisioning profile, so the
  IPA is unsigned as expected.

Previous downloaded artifact (run 52232656032, commit `48a047d98`; the user
reported that its screen was gone and too high):

- The artifact zip (175,983,887 bytes, SHA-256
  `39f1532b8d58cd88e126ef7bcaa3efb35e97b3ba07d7e48045e92158b392c67e`) passed
  `unzip -t` and holds `SRB2-iOS-unsigned.ipa` (176,091,674 bytes, SHA-256
  `f6b4071441fc87fb488735e71871724af5a204f16289a1150569a608faa9e969`). The
  IPA passed `unzip -t` and has 401 entries (393 files and 8 directories,
  196,175,189 bytes before compression). The binary was 17,936 bytes larger
  than the binary from run 52207814814 because it included the UIKit helper
  and the patched SDL2 orientation code from that build.
- `Info.plist` has `CFBundleIdentifier` `org.srb2.ios`, version `2.2.15`,
  `MinimumOSVersion` `15.0`, `DTSDKName` `iphoneos26.5`, `CFBundleIconName`
  `AppIcon`, `UILaunchStoryboardName` `LaunchScreen`, `UIRequiresFullScreen`
  true, landscape-only orientations for iPhone and iPad, and `UIDeviceFamily`
  1 and 2. `Assets.car`, the app icons, `LaunchScreen.storyboardc`, the `.pk3`
  files, `models.dat`, and the `models/` tree are in the app root. There is no
  `_CodeSignature` directory, so the IPA is unsigned as expected.

Earlier downloaded artifact (run 52207814814, commit `4864e289f`; the user
reported that the game appeared in the top-left corner):

- The artifact zip (175,981,149 bytes, SHA-256
  `189256f718dfe4a1b9f019301d3331330566327b61e39e0ef4d20de58a552f0e`) passed
  `unzip -t` and holds `SRB2-iOS-unsigned.ipa` (176,089,547 bytes, SHA-256
  `d074189aabb40ebe89e8f4b6049dcae4f4f376247bc36aedb6e06ad8ddafe19c`). The
  IPA passed `unzip -t` and has 401 entries, 393 of them files (196,157,253
  bytes before compression).
- `Payload/SonicRoboBlast2.app/SonicRoboBlast2` is a Mach-O 64-bit arm64
  executable (6,322,016 bytes, SHA-256
  `d724c699bf1d1d3fe5c12aa5d08d7dc144fa5f2350cd943bd7decb196c4f6128`, 80 bytes
  larger than the binary from run 52199763411) and contains the
  `_I_IOSGetLogicalScreenSize` symbol.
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

Not verified on device: the Files app folder and add-on loading, the black
side bars of the 16:10 aspect fit, the hidden camera touch area, the Add-ons
menu layout, code signing, installation, audio, controllers, and online play
for run 52408071563. No simulator run was made for run 52408071563. The user
reported that the IPA from run 52368856305 worked on an iPhone 13 with iOS 26
and that the screen worked perfectly. The user reported that the IPA from run
52267971792 worked on an iPhone 13 with iOS 26 after re-signing, but the
screen filled the display only with the signer's compatibility mode, the
camera turned when the left joystick moved, and the keyboard sometimes opened
on a new save game. An earlier simulator run of run 52271133628 (commit
`1a41e2087`) showed the intro across the full display; the title screen,
menus, and gameplay still need a check on hardware.
