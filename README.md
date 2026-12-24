# Demo Disk • PangeaSuperCorp

Playable milestone 03. A native C++20 disc launcher with six short games and two skippable in-engine presentations. This is an early development build.

## macOS

Install Xcode Command Line Tools with `xcode-select --install` if missing. With Homebrew installed, run `brew install cmake` if needed. From the repository root run the following.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
open build/DemoDisk.app
```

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

Use arrows or a D-pad / left stick. Enter, Space or A confirms. B or Z is secondary. X is alternate. On gamepad use south, east and west respectively. Escape or Start pauses, then B returns to the disc. Escape exits from the menu. X opens settings. Click a cover to select, click again to play. Any new key or button skips a presentation.

* **Arcana** • Spend power on cards before the enemy attacks. Play matching ranks or suits consecutively to stack bonus damage. Ward absorbs damage. Pick a reward after each victory and clear nine gates.
The three 3D adventures use the left stick for movement and the right stick for camera yaw and pitch. On keyboard use WASD or arrows to walk, J/L to turn and I/K to look up/down. Space is south, B is east, X is west and E is north. Button labels in the HUD follow Xbox positions.

* **White Signal** • South jumps, east reloads, north interacts and west toggles the flashlight. Hold LT to aim, RT to fire. On keyboard use Space, R, E, F, Shift and Ctrl respectively. Right and left mouse buttons also aim and shoot. Use the ramp on the left or stand on the lift to the right and interact. Restore power at the glowing upper console, return downstairs, open the far door and activate the mast outside.
* **Willow Reins** • Approach the horse. B grooms it, X changes coat and south mounts. Use north near the guide while mounted to start each five-gate trial. Ride toward the radar dot. South jumps while riding. North dismounts away from the guide. A completed trial returns you to the guide for the next start.
* **Thornbloom** • Use north near the green gardener to begin. Move to the marked seal, then use north to summon a guardian. South strikes, east casts magic, west switches weapons. Visit the orange merchant near the eastern house to trade coins or the gardener to recover. Clear all six seals.
* **Verdant Depths** • Jump with south and land on enemies to bounce. East extends the tongue in the facing direction. West toggles the map. Logs move, mushrooms launch you and cracked ledges collapse and reset. Five shells restore one life. Clear all enemies to exit right. Double jump, extra reach and speed activate in rooms 5, 9 and 11.
* **Y2K RCR** • Tune with B and change cars with X near the start. A enters or leaves the car. Hold up, steer through eight gates and beat the time limit on three runs.

Settings and completion stars persist in SDL's per-user PangeaSuperCorp/DemoDisk preference directory. Runs reset on exit.

## Development

Use `build/DemoDisk.app/Contents/MacOS/DemoDisk --game white_signal` for direct launch on Mac. Other IDs are in assets/slots.txt. Also accepts `--skip-intro`, `--renderer auto`, `--debug`, `--validate-assets` and `--self-test`. The last two run the same headless checks. Set DEMO_CAPTURE=1 for BMP captures in the asset parent directory of a writable development build.

On a headless Linux builder add `-DSDL_UNIX_CONSOLE_BUILD=ON` at configure time. CTest checks asset decoding, slot transitions, five-second card timing, pause/menu navigation, racing with simulated input, and prepared-state checks of lift travel, climbing, door collision, hitscan occlusion, riding gates, guardian fights, stomps, pickups and defeat. It does not establish whole-game balance or hardware compatibility.

The launcher owns input, audio and fixed 60 Hz updates in src/main.cpp. src/render.hpp holds shared drawing and projected rotor geometry. src/games.hpp defines shared input and includes station.hpp, valley.hpp and depths.hpp. The player and enemy sheets motion.png and wild.png use four columns and four rows. regions.png stacks the grotto above the temple. pickup.wav plays on a separate sound stream. Replace titles and control hints in assets/slots.txt in place, preserving order and pipe separators. Keep covers.png at 1920x720 (three columns of 640x360 game captures in two rows). The texture atlas tiles.png, foliage sheet sprites.png and animation sheet motion.png each use a 4 by 4 grid. Tarot art uses a 3 by 2 grid. Set DEMO_VIDEO=1 alongside DEMO_CAPTURE=1 to save a 20 fps BMP sequence from simulated inputs. WAV files 0 through 5 follow game order and 6 is the menu. Rebuild the default target to copy changes. Cover art, sprites and backgrounds were generated for this project. Music uses excerpts of a Sound-generated sampler.

SDL 3.2.20 is fetched under the zlib license. Vendored stb_image and stb_easy_font include their MIT/public-domain terms.

## Scope remaining

Four games use a CPU triangle rasterizer with perspective-correct texture sampling, near clipping and a depth buffer at 480x270. SDL presents the result and draws the HUD. Metal on macOS handles presentation, not 3D rasterization. The menu combines a projected rotor and a prerendered housing. The procedural models and lighting are early work. Larger explorable worlds, production animation, advanced retro shaders, separate game manifests, asynchronous streaming and a full accessibility suite remain open. Arcana uses six card families and numeric bonuses. White Signal has a compact two-level station, four sentries, one lift and two doors. Willow and Thornbloom share a bounded valley with different objectives. House interiors and full NPC schedules are absent. Driving remains course-based. Verdant Depths has a linear room sequence with upgrades tied to room number. The media slots use timed artwork sequences without MP4 decoding. Music loops are short and the shell chime is currently the only dedicated gameplay sound effect. Final content counts, campaign lengths, performance targets, Steam integration, signing and platform QA have not been completed.
