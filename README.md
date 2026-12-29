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
  CardputerZero resolution. The gameplay minimap bubble has a rotating
  N/E/S/W compass around its edge, and the full-screen map draws the player as
  a pink/white arrow pointing in the direction you face.
- **Street Mode:** a new ride entry that shares the free-city island. Step out
  of the car, walk around, and take any parked or stopped vehicle. Cars wait
  for forward to start and support braking and reverse; getting hit knocks you
  down until you get up. Traffic drivers react on foot: polite drivers stop,
  nervous ones try to drive off, and aggressive drivers swerve, accelerate and
  try to run you over. Press `E` next to a moving car to grab on and trade
  places with the driver; hold on while they react, or get shaken off.
  You start in your own hero car: a distinct black-trimmed pink/yellow car
  that stays yours across save/Continue, can be painted or upgraded at the
  garage (armor, engine, turbo), and is stored by identity in the impound lot
  when caught driving. Hard crashes damage the hero car (shown by a CAR bar
  under the coins; roughly 30 full-speed hits to burn out); at zero durability
  it bursts into flames, throws you out, and regenerates next to you with all
  paid-for upgrades intact. The safe house also repairs crash damage. Other
  cars that get hit hard may also catch fire and burn away. Pedestrians react
  to carjackings and shoves, and you can talk to them or shove them with
  consequences; some brave characters get up angry, show a tiny `!`, and fight
  back with character-specific lines. Fighting pedestrians take 2-3 shoves to
  knock out, and each hit they land costs 1 health (with a short grace period)
  so fights remain a health battle. On-foot assaults only add a wanted star
  once every 3 seconds, so a street fight no longer spikes to 5 stars
  instantly. Free City keeps its usual driving start, and `E` also gets out
  there.
- **Venue doorways:** marked signs near the start open simple venue overlays on
  foot: an arcade with Tetris vs CPU, a garage with paint (5 coins per color
  change) and hero upgrades (ARMOR cuts crash damage, ENGINE adds speed, TURBO
  lengthens boost and speeds recharge; 10 coins for level 1 and 25 for level
  2), a diner (3 coins restores health), a safe house that clears wanted stars,
  refills boost and repairs the hero car, an impound lot to reclaim a car taken
  when caught while driving, and a job board. Venues are also marked on the
  city map with colored dots and A/G/S/D/I/J letters when zoomed in. The arcade's Tetris vs CPU includes a
  ghost piece for your playfield. Street Mode has 5 health pips; being run over costs one, and at
  zero you wake at the safe house after losing half your coins.
- **City jobs:** accept a **DELIVERY** (+15 coins, pick up a package then
  deliver it) or **TAXI** fare (+18 coins, stop beside a passenger then drive
  them to their stop) at the Job Board. Active jobs show a timer/distance pill,
  a pulsing target on the map, and a floating world beacon; taxi pickup and
  drop-off need the car slowed down. Job times, rewards, and radii live in
  `config.h`, and active jobs persist in the save.
- **Service pads & repair kits:** four painted service circles stand out on the
  map and in the world (central park, Harbor plaza, north-east park and
  north-west park). Park the hero car on one and an inline prompt appears with
  no full-screen menu: `H` cycles REPAIR, PAINT and ARMOR/ENGINE/TURBO upgrade
  options, and `E` pays and applies the selected one (repairs cost 2 coins per
  started 20 missing durability; paint 5; upgrades 10/25). Two random blue
  repair kits spawn on walkable/drivable land and restore +15 hero durability
  when collected on foot or with the hero car. The Safe House still repairs
  fully for free, and flame-out still regenerates the car at full durability.
- **Harbor District:** the south-east waterfront blocks are redrawn into a
  distinct low-rise industrial district with teal/rust warehouses, yellow roof
  trim, big loading bays, street lamps, a small open plaza, yellow map blocks,
  and a `HARBOR DISTRICT` toast when you enter it. It uses the existing roads
  and save coordinates, so it is low-risk. A larger countryside expansion is
  still deferred.
- **Beach props:** dry beach sand has umbrellas, chairs, towels, and balls.
  Walk into them in Street Mode to push chairs and umbrellas around, roll or
  kick balls, and walk over towels.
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
  footsteps, doors, shoves, hits, talk, paint, UI) and two looping radio
  tunes (chill and upbeat), with Sound and Radio toggles in Settings. Desktop
  uses SDL2 audio; the device uses ALSA through `libasound` with graceful
  fallback when no device opens. Radio playback uses three streaming presets
  started with the system `ffplay` player while in a car: **Rock** (Radio
  Paradise Rock), **Rap** (RPR1 Hip Hop), and **Country** (181.FM Kickin'
  Country). If the network or a stream is unavailable it falls back to the
  built-in chill/upbeat loops. `R` toggles the radio off/on (sound effects
  only), and `T` cycles stations while driving; the selected station is
  remembered. The Settings **SET RADIO** row opens a dedicated submenu with
  Radio On/Off, three station slots, **SEARCH + ADD**, **DELETE SLOT** and
  **RESET DEFAULTS**. Search queries the Radio Browser API asynchronously via
  `libcurl` (with typed query entry); results can replace any slot, and slots
  are saved in persistent settings. Volume and mute are adjusted in game with
  `Fn+A` (mute), `Fn+S` (down), and `Fn+D` (up) and are remembered between
  runs; the desktop emulator uses `0`, `-`, `=`, and `T` for the same
  controls. Wanted stars no longer loop a siren: gaining a star plays a short
  siren chirp and losing one plays a soft settle tone. Only a stolen police car
  with its siren on (`G`) loops the siren, and `P` toggles all police siren
  audio on/off (remembered).
- **Wanted stars and police:** on-foot crimes add a star at most every 3
  seconds, and one wanted star cools down every 12 seconds while hidden from
  police. Police spawn more slowly (every 4 seconds), top out at 4 cars at 5
  stars, drive at tuned speeds, and now lose sight of you: they drive to the
  last place they saw you and search nearby blocks instead of always knowing
  your position. Being busted takes 5 police ram hits (2.5 seconds apart) or
  holding still next to a car for 2 seconds. Ramming a police car from behind
  no longer counts as a police hit, and cop cars can catch fire like other
  cars. The Safe House still clears all wanted stars if you can reach it.
- **Snipe hunt:** three hidden snipes are always out in the city on dry
  walkable/drivable land (streets, sidewalks, parks, plazas, grass and beach),
  never shown on the map. Walk or drive over one to collect it; a new one
  spawns elsewhere. Collected snipes come in six colour variants (ROSE, SKY,
  GOLD, MINT, LILAC, PEARL) and are never spent. The total and per-variant
  counts live in the **STATS** page rather than on the main HUD; press Enter on
  the SNIPES row to open the collection page.
- **Profile stats and style rating:** the **STATS** page (right of the two goals
  pages, in **GOALS**) shows lifetime play time, coins held/collected/spent/lost,
  snipes, jobs, shoves, people hit by car, police fights, police cars burned,
  times caught/evaded, street fights won, and stars earned. Coin losses are
  fixed penalties: 5 coins when caught by police, 3 coins when knocked out on
  foot. A smoothed aggression meter rates your
  play style from `CHILL CRUISER` through `CITY REGULAR`, `TROUBLEMAKER`,
  `MENACE`, and `MANIAC`; trouble raises it, snipes/coins/jobs/evading and quiet
  driving cool it down. Stats are stored in their own profile save and survive
  New Game and Continue.
- **Career goals:** a **GOALS** entry in the main menu shows two pages of
  run milestones with checkboxes and progress. Coin goals now require holding
  10/50/100/250/500 coins in your current wallet and unlock once per run.
  Page 1 also covers taking a car from each driver type, visiting all five
  venues, winning the arcade, stealing a police car, escaping cops at the safe
  house, and reaching five wanted stars. Page 2 has advanced goals: three
  arcade wins, 25 cars taken, three police cars stolen, three safe-house
  escapes, three 5-star runs, and finishing page 1. Goal progress survives
  Continue and is cleared when a New Game starts.
- **Continue / New Game:** city and Street Mode runs auto-save the player
  state (position, on-foot/vehicle state, paint, health, coins, wanted stars,
  impound state, last parked car, hero durability and garage upgrades) when
  paused, when exiting to the menu, and periodically. The main menu shows **CONTINUE** when a save exists;
  **PLAY** starts a new game choice. Traffic and pedestrians regenerate on
  load.
- **Persistent settings:** file-backed `Preferences` replacement under
  `$XDG_CONFIG_HOME/microtheft/` (or `~/.config/microtheft/`).

## Controls

| Action | Keys |
| --- | --- |
| Drive / steer / change lanes | Left / Right arrows, A / D, or W / S |
| Walk (Street Mode) | W / S or F / X to walk, A / D or Z / C to turn (arrow keys also work) |
| Use / talk / enter, grab or leave a vehicle | E |
| Shove (Street Mode) | Ctrl |
| Boost (in the city) | Shift |
| Siren toggle (stolen police car) | G |
| Siren audio toggle (wanted chirps + cop loop) | P |
| Radio setup / station search | W/S choose, Enter select, Esc back; type letters/numbers in search |
| Service pad: cycle repair / paint / upgrade option | H |
| Map (free city) | M |
| Toggle radio | R |
| Cycle radio station (in car) | T |
| Volume / mute (device) | Fn+A mute, Fn+S down, Fn+D up |
| Select / pause / confirm | Enter or Space |
| Back / resume / quit from main menu | Esc or Backspace |

Arrow/A-D/W-S keys repeat when held for menus, steering, and walking. Esc
pauses during driving, backs out of menus and settings, resumes a paused
city/road game, and quits only from the main menu or intro. On foot, press `E`
next to a parked or stopped car to get in, a moving car to grab on, or near a
pedestrian to talk; while driving, `E` gets out. In Street Mode on foot,
`Ctrl` shoves a nearby pedestrian. On the CardputerZero keyboard the arrow keys
are the Fn layer on `F/X/Z/C`; the game accepts `F/X/Z/C` directly without Fn
as well. In Street Mode, a car stays stopped after you get in: press forward
(`W`, `F`, or Up) to start driving and back (`S`, `X`, or Down) to brake to a
stop. Press and hold back again while stopped to reverse; releasing back stops.
Reverse has no auto throttle. Double-tap forward on foot to toggle auto-walk
and steer with left/right. A moving car can be grabbed from the side and held
onto; the driver's personality decides whether you get in or get shaken off. A
stolen police car keeps its flashing roof lights and siren (toggle with `G`)
and drives faster than normal cars. Venue doors are painted on the building
walls with a small colored awning strip instead of floating signs.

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

The packaged artifact is written to `dist/` (current version: `0.2.3`,
`MicroTheft_0.2.3_rev1_arm64.deb`).

## Source layout

| Path | Purpose |
| --- | --- |
| `src/game/` | Ported game headers: rules, 2D/3D road views, native wide free city, menus, sprites, venue overlays (`venues.h`) |
| `src/game/game_app.cpp` | The original sketch loop adapted to a cooperative CardputerZero tick |
| `src/game/boards/cardputerzero.h` | Board hooks, main RGB565 canvas, city presentation, battery hook |
| `src/game/world/` | Free-city engine: renderer, traffic, people, driver traits, foot mode, doors/venues (`doors.h`), jobs (`jobs.h`), beach props (`beach.h`) |
| `src/compat/` | Arduino, `Arduino_GFX`, `Preferences`, timing, and random shims |
| `src/platform/` | Keyboard/text input, synthesized audio (`mtz_audio`), ffplay stream radio (`mtz_stream`), Radio Browser client (`mtz_radio_browser`), battery sysfs reader, shared screen/framebuffer |
| `src/app/` | LVGL display/desktop emulator lifecycle |
| `tools/make_icon.py` | Generates the 256x256 game icon |
| `game-main/` | Original ESP32 Arduino project, kept unchanged for reference |

## Screenshots

| | |
| --- | --- |
| ![](screenshot/microtheft-street.png) | ![](screenshot/microtheft-harbor.png) |
| ![](screenshot/microtheft-city.png) | ![](screenshot/microtheft-citymap.png) |
| ![](screenshot/microtheft-arcade.png) | ![](screenshot/microtheft-jobs.png) |
| ![](screenshot/microtheft-paint.png) | ![](screenshot/microtheft-diner.png) |
| ![](screenshot/microtheft-road3d.png) | |
| ![](screenshot/microtheft-settings.png) | ![](screenshot/microtheft-view.png) |
| ![](screenshot/microtheft-howto.png) | ![](screenshot/microtheft-goals.png) |
| ![](screenshot/microtheft-stats.png) | ![](screenshot/microtheft-snipes.png) |
| ![](screenshot/microtheft-service.png) | ![](screenshot/microtheft-radio.png) |
| ![](screenshot/microtheft-radio-search.png) | |


## Credits and license

Micro Theft is a fan-made, non-commercial project. Original game code and art
are MIT licensed (see `game-main/LICENSE`). The CardputerZero port keeps the
same license.
