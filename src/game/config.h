#pragma once
// All tuning values live here. Pins are in the board file (see src/board.h).

// ---------- Display extras --------------------------------------------------
#define SHOW_FPS  0            // 1 = frame counter at the bottom of the screen
#define DEBUG_LOG 0            // 1 = print lane changes, hits and police to the serial port

// ---------- Intro -----------------------------------------------------------
#define INTRO_SPEED      1.3f  // grid and palm speed
#define LOADING_SECONDS  3.0f  // all pictures of the loading screen together

// ---------- Game ------------------------------------------------------------
#define ROAD_SPEED_START 100.0f   // px per second
#define ROAD_SPEED_MAX   280.0f
#define ROAD_SPEED_RAMP  4.0f     // px per second, added every second
#define TRAFFIC_SPEED_MIN 40.0f   // traffic drives at a random speed between these two,
#define TRAFFIC_SPEED_MAX 68.0f   // so the road speed minus this is how fast you close in
#define SPAWN_START      1.8f     // seconds between cars at the start
#define SPAWN_MIN        0.45f
#define SPAWN_RAMP       0.024f   // seconds removed from the gap every second
#define TAXI_PERCENT     20       // share of taxis in normal traffic
#define FIRST_POLICE_MIN 1.5f     // first police warning comes at a random second in this range;
#define FIRST_POLICE_MAX 4.5f     // the car shows up ~1 s later (MAX 0 = off)
#define POLICE_AFTER     8.0f     // no random police before this many seconds
#define POLICE_CHANCE    0.12f    // chance per spawn
#define POLICE_PER_STAR  0.06f    // extra chance per wanted star
#define POLICE_WARNING   1.0f     // siren lights shown before police arrive
#define POLICE_SPEED_START 35.0f  // how fast police catch up at the start (px per second)
#define POLICE_SPEED_MAX   80.0f
#define POLICE_SPEED_RAMP  0.6f   // added every second
#define POLICE_GAP       40.0f    // police keep this distance behind a blocking car
#define YIELD_SPEED      70.0f    // how fast cars move out of the police lane
#define LANE_SLIDE       12.0f    // how fast your car slides to the next lane
#define MAX_STARS        5        // this many crashes ends the run (wanted)
#define SIREN_SECONDS    1.4f     // flashing lights before the wanted screen
#define CAUGHT_SECONDS   1.0f     // the catch stays on screen this long before the caught screen

// ---------- Coins -----------------------------------------------------------
#define COIN_GAP_MIN     2.0f     // seconds between coin rows, picked at random
#define COIN_GAP_MAX     4.5f     // between these two
#define COIN_ROW         3        // coins in a row
#define COIN_SPACING     36.0f    // px between coins in a row

// ---------- Stars on the road -----------------------------------------------
// A white star takes one wanted star away, a blue super star takes all of them.
// They only appear while you have wanted stars.
#define STAR_GAP_MIN     9.0f     // seconds between road stars, picked at random
#define STAR_GAP_MAX     16.0f    // between these two
#define SUPER_STAR_PERCENT 20     // share of road stars that are blue super stars

// ---------- 3D view ---------------------------------------------------------
#define VIEW_3D_DEFAULT  1        // view on the first start: 1 = chase camera (3D), 0 = top-down (2D)
#define PLACE_DEFAULT    1        // where the 3D road runs: 0 = highway, 1 = beach, 2 = city
#define TIME_DEFAULT     1        // time of day there: 0 = day, 1 = sunset, 2 = night
#define SPEED_3D         2.0f     // the 3D road is this much faster and longer than the 2D one
#define AHEAD_3D         600.0f   // how far ahead cars and coins appear in 3D (game px)
#define CURVE_MAX        0.0016f  // how hard the 3D road bends (0 = straight)

// ---------- Free city -------------------------------------------------------
// Distances are in streets: 1 = the width of a street, from house to house.
#define WORLD_FPS        30       // pictures per second
#define WORLD_DEFAULT    1        // 1 = the free city is the first choice after Play, on boards that have it
#define WORLD_SPEED      0.58f    // your car, per second
#define WORLD_SPEED_TURN 0.4f     // the same in a turn
#define WORLD_WALK_SPEED 0.30f    // your character on foot, per second
#define WORLD_WALK_BACK  0.16f    // the same walking backwards
#define WORLD_WALK_TURN  3.0f     // how fast the walker turns, radians per second
#define WORLD_REVERSE_SPEED  0.26f   // backing up while holding back, per second
#define WORLD_COP_SPEED      0.72f   // a stolen police car, per second
#define WORLD_COP_TURN       0.48f   // the same in a turn
#define WORLD_BOOST_SPEED    0.88f   // your car while boosting, per second
#define WORLD_BOOST_SECONDS  1.2f    // how long one burst of speed lasts
#define WORLD_BOOST_COOLDOWN 8.0f    // seconds from a boost until the next one
#define WORLD_TRAFFIC    24       // cars that drive around you
#define WORLD_PEOPLE     16       // people around you, fewer than there are characters
#define WORLD_STAR_SECONDS   12.0f   // until one wanted star goes away while hidden from police
#define WORLD_COP_EVERY      4.0f    // seconds between two new police cars
#define WORLD_HOLD_SECONDS   2.0f    // standing next to a police car for this long = caught
#define WORLD_HITS           5       // the police ram you this often = caught
#define WORLD_COP_HIT_SPEED  0.26f   // a police ram only counts as a hit at least this fast, cells per second
#define WORLD_COP_HIT_EVERY  2.5f    // seconds between counted police ram hits
#define WORLD_COP_SEARCH_TIME 1.2f   // seconds a cop searches the last seen spot before moving on
#define WORLD_CAUGHT_SECONDS 3.0f    // the message stays this long
#define WORLD_COIN_LOSS_CAUGHT 5     // fixed coins lost when the police catch you
#define WORLD_COIN_LOSS_KNOCKED_OUT 3 // fixed coins lost when knocked out on foot
#define WORLD_DAY_SECONDS    288.0f  // a whole day at normal speed
#define WORLD_FIGHT_HITS     3       // shoves needed to knock out a fighting pedestrian
#define WORLD_FIGHT_HIT_SAFE 0.8f    // seconds of grace between pedestrian hits
#define WORLD_FOOT_STAR_COOLDOWN 3.0f // seconds between wanted-star gains from on-foot assaults
#define WORLD_CAR_FIRE_CHANCE 0.25f  // chance a non-hero car catches fire on a hard hit
#define WORLD_CAR_FIRE_MIN_SPEED 0.32f // closing speed needed to roll for a car fire
#define WORLD_CAR_BURN_SECONDS 6.0f  // how long a regular burning car stays before disappearing
#define WORLD_CAR_FIRE_ROLL_COOLDOWN 1.0f // seconds between fire rolls for one collision

// ---------- City jobs --------------------------------------------------------
#define JOB_DELIVERY_TIME    70.0f   // seconds to pick up and deliver a package
#define JOB_DELIVERY_REWARD  15      // coins for a completed delivery
#define JOB_DELIVERY_RADIUS  0.95f   // cells from the target that count as arrival
#define JOB_TAXI_TIME        80.0f   // seconds to collect and drop off a fare
#define JOB_TAXI_REWARD      18      // coins for a completed taxi fare
#define JOB_TAXI_RADIUS      1.0f    // cells from the target that count as arrival
#define JOB_TAXI_STOP_SPEED  0.22f   // taxi pickup/drop-off needs the car this slow

// ---------- Snipe hunt and profile stats -------------------------------------
#define SNIPE_ACTIVE         3       // hidden snipes in the city at once
#define SNIPE_VARIANTS       6       // collectible colour variants
#define SNIPE_PICKUP_FOOT    0.32f   // cells from a snipe that collect it on foot
#define SNIPE_PICKUP_CAR     0.12f   // extra radius when a car touches a snipe
#define SNIPE_MIN_PLAYER_DIST 3.5f   // never spawn right on top of the player
#define SNIPE_MIN_GAP        4.0f    // spacing between active snipes
#define STATS_HEAT_MAX       100.0f  // top of the aggression meter
#define STATS_HEAT_COOL_PER_SEC 0.12f // quiet-time cooling on the aggression meter
#define STATS_HEAT_SHOVE     4.0f    // heat per pedestrian shove
#define STATS_HEAT_CAR_HIT   7.0f    // heat per person hit with a car
#define STATS_HEAT_FIGHT_WIN 5.0f    // heat per street fight won
#define STATS_HEAT_POLICE_FIGHT 6.0f // heat per player/police collision
#define STATS_HEAT_COP_BURN  10.0f   // heat per police car burned
#define STATS_HEAT_CAUGHT    4.0f    // heat per time busted
#define STATS_HEAT_COIN      0.06f   // calm per coin collected
#define STATS_HEAT_SNIPE     2.0f    // calm per snipe collected
#define STATS_HEAT_JOB       4.0f    // calm per completed job
#define STATS_HEAT_EVADE     3.0f    // calm per evaded chase
#define STATS_HEAT_SAFEHOUSE 6.0f    // calm per safe-house wanted clear

// ---------- Repair kits and service pads -------------------------------------
#define REPAIR_KITS          2       // random repair kits on the map at once
#define HERO_REPAIR_PICKUP   15.0f   // hero durability restored by one repair kit
#define REPAIR_KIT_MIN_PLAYER_DIST 4.0f // repair kits spawn away from the player
#define REPAIR_KIT_MIN_GAP   6.0f    // spacing between active repair kits
#define SERVICE_PAD_RADIUS   0.80f   // how close the hero car must be to a service pad
#define SERVICE_PAD_STOP_SPEED 0.12f // service prompt needs the hero car nearly stopped
#define SERVICE_PAINT_COST   5       // paint cost at a service pad (same as garage)
#define SERVICE_REPAIR_COST_STEP 2   // coins per repair cost step
#define SERVICE_REPAIR_COST_HEALTH 20.0f // missing durability per repair cost step

// ---------- Hero car durability and upgrades ---------------------------------
#define HERO_HEALTH_MAX       100.0f  // durability of the owned starter car
#define HERO_CRASH_COOLDOWN   0.55f   // seconds between two damaging impacts
#define HERO_CRASH_MIN_SPEED  0.26f   // closing speed below this only bumps, no damage
#define HERO_CRASH_FULL_SPEED 0.85f   // closing speed for a full-strength crash
#define HERO_CRASH_DAMAGE     3.4f    // damage of a full-speed crash (~30 full hits to burn)
#define HERO_BURN_SECONDS     3.0f    // wreck burns this long before regenerating at the safe house
#define HERO_UPGRADE_MAX      2       // levels per garage upgrade
#define HERO_ARMOR_CUT        0.25f   // crash damage cut per armor level
#define HERO_ENGINE_BONUS     0.08f   // top-speed bonus per engine level
#define HERO_TURBO_BONUS      0.30f   // extra boost seconds per turbo level
#define HERO_TURBO_COOLDOWN_CUT 0.18f // boost cooldown cut per turbo level
#define HERO_UPGRADE_COST1    10      // cost of the first level of any upgrade
#define HERO_UPGRADE_COST2    25      // cost of the second level
