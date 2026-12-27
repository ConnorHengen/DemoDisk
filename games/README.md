# Game development

Each module owns its game header and an assets directory. CMake copies the contents of each directory into the runtime assets folder alongside the shared files. Use unique filenames across modules. Changes to assets require building the default target.

The modules still depend on Demo Disk. The launcher provides input, SDL resources, profiles, the 60 Hz clock and scene transitions. The shared renderer is in src/world.hpp and src/render.hpp. Hockey includes a separate 120 Hz simulation and two-player input handling. It stores Cup progress and settings alongside the active profile.

| Module | Direct launch ID | Entry point |
|---|---|---|
| arcana | arcana | Arcana |
| station | white_signal | Station |
| valley | willow_reins | Valley |
| hockey | feudal_ice | ice::App |
| depths | verdant_depths | Depths |
| racing | y2k_rcr | Race |
| summit | summit | Summit |
| yokai | yokai | Yokai |

For example, run `build/DemoDisk.app/Contents/MacOS/DemoDisk --game yokai` after building on macOS. On Linux run `build/DemoDisk --game yokai`.

## Current controls and progression

- **Arcana** — Triangle opens the binder from pack selection. Left and right browse all 78 cards. Drafted rarities persist. Major cards have an additional printed trait. Minor suits add damage, healing, venom or armour. Three plays in the same family on one turn deal eight extra damage.
- **White Signal** — Damaging a fuse box sufficiently causes an outage. Switching off the flashlight reduces visibility on both sides. Destroying a rack alerts guards for eight seconds. The power panel clears both conditions. Rupturing tanks hurts nearby actors. The medic heals once.
- **Willow Reins** — Trust and the best three-rail course time persist. Use partial stick travel for slower gaits. Sprint increases top speed.
- **Feudal Ice** — Pause or finish a game to compare attempts, passes and checks. Attempts count shot releases, including misses. Passes count releases.
- **Techno Treefrog** — Each trail contains three vaults with different shell layouts and timers. Strike a rock with R1 and enter with Triangle. All nine completions are tracked separately. Hold jump for greater height.
- **Y2K RCR** — In the garage use Square for paint and Triangle for Stock, Turbo or Grip. Each vehicle saves its own settings. Carry lateral speed through bends and straighten without crashing to bank drift points and boost. Each circuit tracks its fastest finish.
- **Summit Rush** — Hold Triangle or E near a cyan rail to grind. L2 or left Shift brakes. The ice section reduces steering response. Distance and score records are saved when pausing or quitting normally.
- **Toki Doki Yokai** — Triangle cycles arcade, practice and local versus. Square cycles CPU difficulty. Circle selects the second fighter in versus. Player two uses J/L to move, I to jump, K to guard and U/O/P for jab, heavy and special. Player one can use the gamepad or arrows, Space, B, X and left Shift. Cancel a connected jab into a heavy or special. Completed arcade ladders mark the winning fighter.

## Profiles

Open Options from the carousel and use up/down and left/right. Memory Card switches between three independent profiles. The first reads the old four-value profile format. A successful save stages a new file and preserves the previous file with a .bak suffix. Records and settings persist, active matches do not. No game grants rewards to another game.

## Constructed Arcana

From Packs press R1 (Q). Browse with the D-pad. Square adds a copy, Cross removes one, L1 shows the list and R1 cycles three saved decks. L2 + Triangle replaces the current list with an automatic build. Circle returns to Packs. Triangle starts a CPU battle with exactly 20 owned cards, at least one Major and up to two copies of each card.

Play Major cards to fill three reserve slots. Use R1 to choose a creature, Triangle to attach one energy per turn, Circle to retreat for one energy, Cross to play a card and Square to attack or pass. Win by scoring three knockouts or eliminating the last opposing creature. Draft remains a separate mode.

## Additional controls and events

- White Signal adds sprint (L3 / Left Alt) and crouch (R3 / C).
- Willow Reins adds horse recall (R1) and camera recentering (L2). Approach hurdles straight at speed.
- Feudal Ice marks the danger zones before spikes rise in Mayhem.
- Techno Treefrog can grapple a nearby higher platform with Up + Circle.
- Y2K RCR shifts automatically. Watch the rev counter for gear changes.
- Summit Rush charges jumps on hold. Release to launch and let go of L1 before landing a Method.
- Toki Doki Yokai allows a breaker with R1 during a chain of two or more hits for 25 meter. Triangle toggles practice regions.
