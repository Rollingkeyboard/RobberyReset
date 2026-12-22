# Robbery Reset 0.2.1 - Illegal Operations

Story-mode Kerosene 0.14.2-alpha observation addon. No game cooldown, reward, clock, or save is modified. No automatic game-state detection. Close Darner and run .\Install.ps1 with the tested binary, or copy your own build next to Kerosene.asi. Use .\Install.ps1 -Remove to remove the tested build only.

F6 > Addons > Illegal Operations. Choose Kolt & Associates (5) or Kingfishers (3). Operation selects a site by name. Preview Site and Preview Entire Gang list targets without modifying the game. No gang action reads player position or the store radius. Resetting the actual game cooldown is not implemented.

Kingfishers: Fishing Shacks, Sunrise RV Park, Manatee Motel ([reference](https://gta6gps.com/map/places/kingfishers-fishing-shacks)).

Kolt & Associates:
- [June Warehouse](https://gta6gps.com/map/places/kolts-and-associates-june-warehouse)
- [Brooks Boatworks](https://gta6gps.com/map/places/kolts-and-associates-brooks-boatworks)
- [Stash House](https://gta6gps.com/map/places/kolts-and-associates-stash-house)
- [Kingpin Bowling](https://gta6gps.com/map/places/kolts-and-associates-kingpin-bowling)
- [La Cascara Motel](https://gta6gps.com/map/places/kolts-and-associates-la-cascara-motel)

Mark Cleared starts a new observation. Mark On Cooldown works even if cleared before installation. Mark Ready records a confirmed return. Mark Cleared and Mark Ready clear earlier guard and loot notes, so record those separately afterwards. Preview Entire Gang writes detail to ViceHook.log.

Kerosene/addons/io.github.rollingkeyboard.robberyreset/operations-v2.tsv records Unix seconds, site alias, action and a remote marker (older entries have XYZ). Minutes since clearing are real time including time outside the game. Records span save slots. Forget Report clears one local summary but retains the journal history.

## Optional Nearby Stores submenu
Scan Nearby uses horizontal distance and the local Kerosene locations.txt list. The first ten candidate markers go to ViceHook.log. Adjust Store # and scan again if needed. Map markers are approximate and do not establish whether a location can be robbed. Fixes and custom coordinate overrides are not applied.

Start Observation within 75 m, confirm the name and mark Robbed after the event. Check Distance away from the store, then return. Mark Unavailable on a failed retry and Mark Available Again when it refreshes. Only the latter closes the observation. Cancel if the wrong marker was selected. Tracking ends when the plugin unloads.

Kerosene/addons/io.github.rollingkeyboard.robberyreset/observations.tsv contains Unix seconds, marker ID, event, elapsed real seconds since start and, for manual samples, X, Y, Z and horizontal distance. Wanted changes, free-roam autosave completion and player spawns provide context only. Keep game time, mission state and reloads in separate notes. Compare leaving and returning immediately against waiting away and advancing in-game time, using separate saves. Do not infer cooldown duration from a single run.

Build with x64 MinGW-w64:
    g++ -std=c++17 -O2 -Wall -Wextra -static -shared -s addon.cpp -o RobberyReset.asi
    g++ -std=c++17 -static test.cpp -o test.exe
    .\test.exe "path\to\Kerosene\locations.txt"

The test loads the actual plugin with a mock API and expects marker L341 in the standard map. The SDK header is from ACDevkit/Kerosene v0.14.2-alpha, see include/LICENSE. Location data stays with the user's installation and is credited in locations.txt.
