# Micro Theft for CardputerZero

A tiny open city for tiny devices, converted from the Micro Theft ESP32
Arduino sketch to a CardputerZero application.

The original game was written for an ESP32-C3 with a round 240x240 display and
a rotary encoder. This port keeps the game rules, art, menus, free-city
renderer, and layouts, and replaces the Arduino layer with a CardputerZero
display/input/persistence layer.

![Micro Theft running on CardputerZero](screenshot/microtheft-city.png)

## Features

- **Native 320x170 free city:** the city renderer, sky, houses, ground, HUD,
  small map, edge sirens, and full-screen map all draw directly at the
  CardputerZero resolution.
- **Street Mode:** a new ride entry that shares the free-city island. Step out
  of the car, walk around, and take any parked or stopped vehicle. Cars wait
  for forward to start and support braking and reverse; getting hit knocks you
  down until you get up. Traffic drivers react on foot: polite drivers stop,
  nervous ones try to drive off, and aggressive drivers swerve, accelerate and
  try to run you over. Press `E` next to a moving car to grab on and trade
  places with the driver; hold on while they react, or get shaken off.
  Pedestrians react to carjackings and shoves, and you can talk to them or
  shove them with consequences. Free City keeps its usual driving start, and
  `E` also gets out there.
- **Venue doorways:** marked signs near the start open simple venue overlays on
  foot: an arcade with Tetris vs CPU, a paint shop (5 coins per color change),
  a diner (3 coins restores health), a safe house that clears wanted stars and
  refills boost, and an impound lot to reclaim a car taken when caught while
  driving. Street Mode has 5 health pips; being run over costs one, and at zero
  you wake at the safe house after losing half your coins.
- **Full-width menus and overlays:** explicit WIDE layout entries for the intro,
  loading screen, main menu, how-to pages, settings, view panel, pause menus,
  end screens, and 2D/3D road cameras.
- **Keyboard controls:** CardputerZero evdev keyboard, with SDL keyboard support
  in the desktop emulator.
- **Battery status:** reads the CardputerZero battery capacity from sysfs and
  shows the battery icon in the main menu.
- **Performance:** city screens run at the original 30 FPS pace; the road game
  runs at 60 FPS; frozen paused-city frames are reused instead of re-rendering.
- **Sound and radio:** synthesized sound effects (coins, crashes, boost,
  footsteps, doors, shoves, hits, talk, paint, UI) and a looping radio tune,
  with Sound and Radio toggles in Settings. Desktop uses SDL2 audio; the device
  uses ALSA through `libasound` with graceful fallback when no device opens.
  `R` toggles the radio off/on, and the radio alternates between a chill loop
  and a faster upbeat loop.
- **Persistent settings:** file-backed `Preferences` replacement under
  `$XDG_CONFIG_HOME/microtheft/` (or `~/.config/microtheft/`).

## Controls

| Action | Keys |
| --- | --- |
| Drive / steer / change lanes | Left / Right arrows, A / D, or W / S |
| Walk (Street Mode) | W / S or F / X to walk, A / D or Z / C to turn (arrow keys also work) |
| Use / talk / enter or leave a vehicle | E |
| Shove (Street Mode) | Ctrl |
| Boost (in the city) | Shift |
| Map (free city) | M |
| Toggle radio | R |
| Select / pause / confirm | Enter or Space |
| Back / resume / quit from main menu | Esc or Backspace |

Arrow/A-D/W-S keys repeat when held for menus, steering, and walking. Esc
pauses during driving, backs out of menus and settings, resumes a paused
city/road game, and quits only from the main menu or intro. On foot, press `E`
next to a parked or stopped car to get in, a moving car to grab on, or near a
pedestrian to talk; while driving, `E` gets out. In Street Mode on foot, `Ctrl` shoves a nearby
pedestrian. On the
CardputerZero keyboard the arrow keys are the Fn layer on `F/X/Z/C`; the game
accepts `F/X/Z/C` directly without Fn as well. In Street Mode, a car stays
stopped after you get in: press forward (`W`, `F`, or Up) to start driving and
back (`S`, `X`, or Down) to brake to a stop. Press and hold back again while
stopped to reverse; releasing back stops. Reverse has no auto throttle.

## Build

The project follows the CardputerZero CMake presets and packaging contract.

```sh
# Desktop emulator (SDL2, 320x170 window)
cmake --preset linux-x86-64
cmake --build build/linux-x86-64 --config Debug

# CardputerZero arm64 build and Debian package
cmake --preset cp0-cross
cmake --build build/cp0-cross --config Release
cmake --build build/cp0-cross --config Release --target package
```

The packaged artifact is written to `dist/`.

## Source layout

| Path | Purpose |
| --- | --- |
| `src/game/` | Ported game headers: rules, 2D/3D road views, native wide free city, menus, sprites |
| `src/game/game_app.cpp` | The original sketch loop adapted to a cooperative CardputerZero tick |
| `src/game/boards/cardputerzero.h` | Board hooks, main RGB565 canvas, city presentation, battery hook |
| `src/compat/` | Arduino, `Arduino_GFX`, `Preferences`, timing, and random shims |
| `src/platform/` | Keyboard input, battery sysfs reader, shared screen/framebuffer |
| `src/app/` | LVGL display/desktop emulator lifecycle |
| `tools/make_icon.py` | Generates the 256x256 game icon |
| `game-main/` | Original ESP32 Arduino project, kept unchanged for reference |

## Screenshots

| | |
| --- | --- |
| ![](screenshot/microtheft-road3d.png) | ![](screenshot/microtheft-city.png) |
| ![](screenshot/microtheft-citymap.png) | ![](screenshot/microtheft-settings.png) |
| ![](screenshot/microtheft-howto.png) | ![](screenshot/microtheft-view.png) |

## Credits and license

Micro Theft is a fan-made, non-commercial project. Original game code and art
are MIT licensed (see `game-main/LICENSE`). The CardputerZero port keeps the
same license.
