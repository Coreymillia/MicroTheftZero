# Micro Theft for CardputerZero

A tiny open city for tiny devices, converted from the Micro Theft ESP32
Arduino sketch to a CardputerZero application.

The original game was written for an ESP32-C3 with a round 240x240 display and
a rotary encoder. This port keeps the game rules, art, menus, free-city
renderer, and layouts, and replaces the Arduino layer with a CardputerZero
display/input/persistence layer:

- display: 320x170 Linux framebuffer through LVGL 9.5, with a small
  `Arduino_GFX`-compatible RGB565 canvas
- input: CardputerZero evdev keyboard (desktop SDL keyboard for the emulator)
- persistence: file-backed `Preferences` replacement under
  `$XDG_CONFIG_HOME/microtheft/` (or `~/.config/microtheft/`)
- free city: the original 240x240 one-byte-per-pixel city renderer is kept and
  scaled to 170x170 in the center of the wide display; menus and HUD overlays
  are drawn at native 320x170

## Controls

| Action | Keys |
| --- | --- |
| Move / steer / change lanes | Left / Right arrows, A / D, or W / S |
| Select / pause / confirm | Enter or Space |
| Quit from main menu | Esc or Backspace |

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
| `src/game/` | Ported game headers: rules, 2D/3D road views, free city, menus, sprites |
| `src/game/game_app.cpp` | The original sketch loop adapted to a cooperative CardputerZero tick |
| `src/game/boards/cardputerzero.h` | Board hooks, main RGB565 canvas, city scaling/presentation |
| `src/compat/` | Arduino, `Arduino_GFX`, `Preferences`, timing, and random shims |
| `src/platform/` | Keyboard input and shared screen dimensions/framebuffer |
| `src/app/` | LVGL display/desktop emulator lifecycle |
| `game-main/` | Original ESP32 Arduino project, kept unchanged for reference |

## Status / next phases

Phase 1 (done): buildable CardputerZero app, desktop emulator, keyboard input,
persistence, packaging, all modes playable.

Phase 2 ideas:
- native full-width 320x170 layouts for the free city and its HUD
- battery icon from CardputerZero sysfs
- on-device performance tuning and real-hardware checks

## Credits and license

Micro Theft is a fan-made, non-commercial project. Original game code and art
are MIT licensed (see `game-main/LICENSE`). The CardputerZero port keeps the
same license.
