# Robbery Reset 0.1.0 — observation addon

Standalone story-mode Kerosene 0.14.2-alpha addon. This build logs manual observations. It does not reset cooldowns, award money, change the clock or modify saves.

Place RobberyReset.asi next to Kerosene.asi while Darner is closed. Install.ps1 checks the original local build hash. For your own builds, copy the compiled file manually. Remove just this addon to uninstall.

Open F6 > Addons > Robbery Reset - Diagnostics. Scan Nearby uses horizontal distance and the local Kerosene locations.txt list. The first ten candidate markers go to ViceHook.log. Adjust Store # and scan again if needed. Map markers are approximate and do not establish whether a location can be robbed. Fixes and custom coordinate overrides are not applied.

Start Observation within 75 m, confirm the name and mark Robbed after the event. Check Distance away from the store, then return. Mark Unavailable on a failed retry and Mark Available Again when it refreshes. Only the latter closes the observation. Cancel if the wrong marker was selected. Tracking ends when the plugin unloads.

Kerosene/addons/io.github.rollingkeyboard.robberyreset/observations.tsv contains Unix seconds, marker ID, event, elapsed real seconds since start and, for manual samples, X, Y, Z and horizontal distance. Wanted changes, free-roam autosave completion and player spawns provide context only. Keep game time, mission state and reloads in separate notes. Compare leaving and returning immediately against waiting away and advancing in-game time, using separate saves. Do not infer cooldown duration from a single run.

Build with x64 MinGW-w64:
    g++ -std=c++17 -O2 -Wall -Wextra -static -shared -s addon.cpp -o RobberyReset.asi
    g++ -std=c++17 -static test.cpp -o test.exe
    .\test.exe "path\to\Kerosene\locations.txt"

The test loads the actual plugin with a mock API and expects marker L341 in the standard map. The SDK header is from ACDevkit/Kerosene v0.14.2-alpha, see include/LICENSE. Location data stays with the user's installation and is credited in locations.txt.
