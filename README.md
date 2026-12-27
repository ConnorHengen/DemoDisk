# Demo Disk • PangeaSuperCorp

Playable development build. A native C++20 disc launcher with eight short games. This is an early development build.
See [game modules, controls and profile guide](games/README.md) for the latest changes.


## macOS

Install Xcode Command Line Tools with `xcode-select --install` if missing. With Homebrew installed, run `brew install cmake` if needed. From the repository root run the following.

```sh
bash build-mac.sh
ctest --test-dir build -C Release --output-on-failure
open build/DemoDisk.app
```

All eight games run in the same SDL3 process. Feudal Ice uses the game and cup logic and assets from [ConnorHengen/FeudalIce](https://github.com/ConnorHengen/FeudalIce/tree/979abdb6ccfa5296be79c60ceecd7f9cf8705fb3) with SDL3 rendering, input and audio in games/hockey/src. No separate checkout or raylib installation is needed. The CPU renderer uses simplified skater poses and lighting.

For an existing checkout run `git pull --ff-only origin main` first. Keep the default build target so CMake copies the new sprite sheets and sound effects into the app.

Use the default Unix Makefiles generator for these paths. The first configure downloads SDL. The app requests Metal, uses the host architecture, and includes assets under Contents/Resources. No installation or developer account is required for a local build. This build is unsigned and has not been tested on macOS.

## Windows

With Visual Studio 2022 Desktop development with C++ and CMake 3.24 or newer installed, run in PowerShell.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\DemoDisk.exe --renderer direct3d11
```

Keep the assets folder beside the executable. Windows has not been tested.

## Controls

Use arrows or a D-pad / left stick. Enter, Space or A confirms. B or Z is secondary. X is alternate. On gamepad use south, east and west respectively. Escape or Start pauses, then B returns to the disc. Escape exits from the menu. X opens settings. Click a cover to select, click again to play.

* **Arcana** • Choose a set with left/right and a familiar with X. Open three boosters with south and keep three cards from each. In combat, use south to play a card, X to draw once per turn and east to end your turn. Positive effects support your familiar and negative effects target the CPU. Clear three duels.

The two 3D adventures use the left stick for movement and the right stick for camera yaw and pitch. On keyboard use WASD or arrows to walk, J/L to turn and I/K to look up/down. Space is south, B is east, X is west and E is north. A, B, X and Y in this guide correspond to cross, circle, square and triangle.

* **White Signal** • South jumps, east reloads, north interacts and west toggles the flashlight. Hold LT to aim, RT to fire. On keyboard use Space, R, E, F, Shift and Ctrl respectively. RB or Q cycles pistol, shotgun, rifle and ice pick. The pick works without ammo. Explore past the south door for the research wing, a scientist and supplies. Continue past the scientist through the west opening to reach the security wing. Use the two lanes around the control room to flank the riflemen and reach the ammo cache. Shoot glass and terminals to break them. Right and left mouse buttons also aim and shoot. Use the ramp on the left or stand on the lift to the right and interact. Restore power at the glowing upper console, return downstairs, open the far door and activate the mast outside.
* **Willow Reins** • Approach the horse. B grooms it, X changes coat and south mounts. Use north near the guide while mounted to start each five-gate trial. Ride toward the radar dot. South jumps while riding. B sprints and carrots replenish stamina. X at the guide starts a timed three-rail course. Use north at the house west of the guide to enter the stable, B to feed, X to change coat and north to leave. North dismounts away from the guide. A completed trial returns you to the guide for the next start.
* **Feudal Ice** • Left stick skates, R2 passes or switches, circle shoots, square checks, L3 sprints, R1 pokes and L2 brakes. Keyboard controls are WASD to skate, J to pass, K to shoot, L to check, left Shift to sprint, U to deke or poke, Space to stop, I to switch and O to lift the puck.
* **Techno Treefrog** • Select an unlocked trail with left/right and confirm with south. Double jump, bounce off enemies and use east to strike with the tongue. Stomp a deflated puffer. Use R1 or Q to strike spikes or open a shield for a follow-up. Smash cracked rocks and press triangle or E to enter. Gather nine shells in twelve seconds to win a gold frog. Down + Square returns to the island. Follow the arrows past spikes, hanging traps and pits to reach each finish. Death returns you to the last sign. Five shells restore one heart. Gold frogs heal two points and grant speed and a third jump for nine seconds. Completing a trail saves the next unlock.
* **Y2K RCR** • Confirm Quick Race with south or Enter. Pick a car and a circuit with left/right, confirm with south and go back with east. Race two laps against three opponents. Use the left stick to steer, RT to accelerate and LT to brake and then reverse. Hold east to slide. West resets the car on the track, north returns to the garage. Keyboard equivalents are arrows or WASD, B for slide, Space for nitrous, X for reset and E for the garage. A wreck ends the race. At results use X to retry or Enter to choose another car.

Settings and completion stars persist in SDL's per-user PangeaSuperCorp/DemoDisk preference directory. Runs reset on exit.

## Development

Use `build/DemoDisk.app/Contents/MacOS/DemoDisk --game white_signal` for direct launch on Mac. Other IDs are in assets/slots.txt. Also accepts `--skip-intro`, `--renderer auto`, `--debug`, `--validate-assets` and `--self-test`. The last two run the same headless checks. Set DEMO_CAPTURE=1 for BMP captures in the asset parent directory of a writable development build.

On a headless Linux builder add `-DSDL_UNIX_CONSOLE_BUILD=ON` at configure time. CTest checks asset decoding, slot transitions, five-second card timing, pause/menu navigation, racing with simulated input, and prepared-state checks of lift travel, climbing, door collision, hitscan occlusion, riding gates, stomps, pickups and defeat. It does not establish whole-game balance or hardware compatibility.

The launcher owns input, audio and fixed 60 Hz updates in src/main.cpp. src/render.hpp holds shared drawing and projected rotor geometry. src/games.hpp defines shared input and includes station.hpp, valley.hpp, racing.hpp and depths.hpp. The player sheet techno.png uses four columns and six rows. The puffer.png and wild.png sheets use four columns and four rows. regions.png stacks the grotto above the temple. pickup.wav plays on a separate sound stream. Replace titles and control hints in assets/slots.txt in place, preserving order and pipe separators. Keep covers.png at 1920x720 (three columns of 640x360 game captures in two rows). The texture atlas tiles.png, foliage sheet sprites.png and animation sheet motion.png each use a 4 by 4 grid. Arcana builds three 13 by 6 atlases from the oracle sheets. Each set uses the same 78 illustrations with its own palette. Set DEMO_VIDEO=1 alongside DEMO_CAPTURE=1 to save a 20 fps BMP sequence from simulated inputs. WAV files 0 through 5 follow game order and 6 is the menu. Rebuild the default target to copy changes. Cover art, sprites and backgrounds were generated for this project. Music uses excerpts of a Sound-generated sampler.

SDL 3.2.20 is fetched under the zlib license. Vendored stb_image and stb_easy_font include their MIT/public-domain terms.

## Scope remaining

White Signal, Willow Reins, Feudal Ice, Summit Rush and Y2K RCR use a CPU triangle rasterizer with perspective-correct texture sampling, near clipping and a depth buffer at 640x360. SDL presents the result and draws the HUD. Metal on macOS handles presentation, not 3D rasterization. The menu combines a projected rotor and a prerendered housing. The procedural models and lighting are early work. Larger explorable worlds, production animation, advanced retro shaders, separate game manifests, asynchronous streaming and a full accessibility suite remain open. Arcana supports CPU battles only. White Signal has a two-level station with a research wing, eleven hostiles, one lift and two doors. Willow uses a bounded valley. Only the stable is enterable in the valley. Racing uses procedural UV textures, a rigid chassis with limited wheel travel, world-space steering, lateral grip, a sprung chassis with four road samples and simplified collisions. Impact damage limits acceleration and changes the body paint and nose. The three platforming trails share traversal rules and have different enemies, layouts and hazards. Music loops are short. Sound-generated gameplay samples fx0 through fx8 cover jumping, tongue attacks, stomping, injury, checkpoints, crumbling platforms, impacts, skids and engine sound. Samples fx9 through fx37 cover riding, combat, creatures, environmental interactions and cards. Final content counts, campaign lengths, performance targets, Steam integration, signing and platform QA have not been completed.


## White Signal assets

Replace games/station/assets/security.glb, infected.glb or scientist.glb with a T-pose GLB in metres, feet at origin, +Y up and +Z forward. Use triangle meshes and base material colors. The rigid pose system looks for node names starting with Arm, Hand, Leg and Boot. See tools/humanoids.py for the supplied models. Skin weights and animation clips are not imported. The cgltf loader includes its MIT license.

Glass takes two shots. Wall marks use world coordinates and a 96-mark limit with fading above 88. The eastern specimen rooms reconnect to the south lab. In Y2K RCR cyan pickups give boost and green pickups repair damage.

Weapon meshes are separate files in games/station/assets. Replace pistol.glb, scatter.glb, rifle.glb or pick.glb independently. See tools/humanoids.py for scale and orientation. The consoles.png atlas pairs intact and damaged rack and panel textures.

See [vertical-slice notes](VERTICAL-SLICES.md) for proposed next steps.

## New arcade games

* **Summit Rush** (`--game summit`) • Carve with the stick or arrow keys. Hold Cross or Space to preload and release to jump. Pink ramps launch you automatically. In the air steer horizontally to spin and vertically to flip. Grab with Square, Circle or L1. Release before landing and align in half turns with full flips. Gold diamonds refill boost, spent with R2 or left Ctrl. Avoid striped barriers. Cross restarts after three collisions.
* **Toki Doki Yokai** (`--game yokai`) • Choose one of 13 fighters with left and right and confirm with Cross or Space. Walk with left and right, jump with up and guard with L2 or left Shift. Cross or Space jabs, Circle or B strikes heavy and Square or X spends half the blue meter for a special. Win twelve single-round duels. The CPU commits at intervals that shorten with each win. Both sides use the same attack timing, damage and recovery rules.

The transparent sheets in games/yokai/assets/yokai each contain six 256px cells for stance, step, guard, jab, heavy and recoil. Specials reuse the heavy pose with a separate energy effect. Matches rotate through the waterfall bridge, moonlit shrine, bathhouse and forge. The two arcade games share existing disc audio.
