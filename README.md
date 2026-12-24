# Demo Disk • PangeaSuperCorp

Playable milestone 02. A native C++20 disc launcher with six short games and two skippable in-engine presentations. This is an early development build.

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
* **White Signal** • Navigate to the gold tile using left/right to turn and up/down to walk. X cycles the answer. A submits it while standing on the tile. B toggles the lamp.
* **Willow Reins** • B builds trust at the start. X changes coat. A mounts. Hold up and steer through eight of twelve gates on each course.
* **Thornbloom** • Approach the gardener on the left and press A. Strike with A, cast with B and cycle weapons with X. Trade coins at the gardener to heal.
* **Verdant Depths** • Clear each nest with B and move right. A jumps. X toggles the map. Collect five spinning shells to restore one life. Double jump, extra reach and speed activate in rooms 5, 9 and 11.
* **Y2K RCR** • Tune with B and change cars with X near the start. A enters or leaves the car. Hold up, steer through eight gates and beat the time limit on three runs.

Settings and completion stars persist in SDL's per-user PangeaSuperCorp/DemoDisk preference directory. Runs reset on exit.

## Development

Use `build/DemoDisk.app/Contents/MacOS/DemoDisk --game white_signal` for direct launch on Mac. Other IDs are in assets/slots.txt. Also accepts `--skip-intro`, `--renderer auto`, `--debug`, `--validate-assets` and `--self-test`. The last two run the same headless checks. Set DEMO_CAPTURE=1 for BMP captures in the asset parent directory of a writable development build.

On a headless Linux builder add `-DSDL_UNIX_CONSOLE_BUILD=ON` at configure time. CTest checks asset decoding, slot transitions, five-second card timing, pause/menu navigation, both course campaigns with simulated input, and selected victory conditions using prepared states. It does not establish whole-game balance or hardware compatibility.

The launcher owns input, audio and fixed 60 Hz updates in src/main.cpp. src/render.hpp holds shared drawing and projected rotor geometry. src/games.hpp holds game states. Replace titles and control hints in assets/slots.txt in place, preserving order and pipe separators. Keep covers.png at 1920x720 (three columns of 640x360 game captures in two rows). The texture atlas tiles.png, foliage sheet sprites.png and animation sheet motion.png each use a 4 by 4 grid. Tarot art uses a 3 by 2 grid. Set DEMO_VIDEO=1 alongside DEMO_CAPTURE=1 to save a 20 fps BMP sequence from simulated inputs. WAV files 0 through 5 follow game order and 6 is the menu. Rebuild the default target to copy changes. Cover art, sprites and backgrounds were generated for this project. Music uses excerpts of a Sound-generated sampler.

SDL 3.2.20 is fetched under the zlib license. Vendored stb_image and stb_easy_font include their MIT/public-domain terms.

## Scope remaining

Four games use a CPU triangle rasterizer with perspective-correct texture sampling, near clipping and a depth buffer at 480x270. SDL presents the result and draws the HUD. Metal on macOS handles presentation, not 3D rasterization. The menu combines a projected rotor and a prerendered housing. The procedural models and lighting are early work. Larger explorable worlds, production animation, advanced retro shaders, separate game manifests, asynchronous streaming and a full accessibility suite remain open. Arcana uses six card families and numeric bonuses. White Signal uses one dial puzzle format. Riding and driving share a course system with limited walking, no open world and simplified opponents. Thornbloom has one arena and one vendor. Verdant Depths has a linear room sequence with upgrades tied to room number. The media slots use timed artwork sequences without MP4 decoding. Music loops are short and dedicated sound effects remain open. Final content counts, campaign lengths, performance targets, Steam integration, signing and platform QA have not been completed.
