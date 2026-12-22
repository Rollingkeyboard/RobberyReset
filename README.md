# Robbery Reset 0.4.0 - Illegal Operations

Experimental single-player build for Xbox Series 1.0.2.1 (1794606036), ViceHook 0.28.1 and Kerosene 0.14.2-alpha. The 13 layout checks match a local crash dump. The dump lacks the live enterprise array. Its location, lifetime and relationship to actual respawns are unverified in-game. Test in a separate save slot and retain a backup. The game can autosave changed timers.

## In-game timers

Close Darner before running .\Install.ps1. Open F6 > Addons > Illegal Operations and select a gang and Operation. No distance filter or reload is used by the following actions.

- Check Site Timers performs a read-only check. Look for RR4 in ViceHook.log. Start here.
- Reset Site Timers requests a one-time change for the selected location.
- Reset Gang Timers targets the five Kolt or three Kingfishers locations. Unregistered sites are skipped only if live stats confirm no progress.

The addon checks for adjacent Data and GangsData headers in writable game image sections. A missing or ambiguous table stops the request. If you see Valid tables=0, no changes were made. A unique table can still be a temporary copy. Free-roam checks and event guards reduce risk but cannot guarantee safety. Progress and timer checks happen before writes. The only requested changes are the three 32-bit fields at 0x2c, 0x30 and 0x34 in each 88-byte row. Attack history, robbery history, status, loot, tasks, stats, shared cooldown groups and the world clock are left alone. There is no forced spawning.

The initial check compares full changed records. Failed writes trigger best-effort rollback while records still match. If rollback is uncertain, further writes are blocked. Avoid saving and restore your backup. A second read about two seconds later reports whether zeros persisted. Check gameplay separately. The game may recalculate timers, use separate cooldown groups or require leaving the area. Keep RR4 log lines for diagnosis.

## Live diagnostics on build 1794606036

Close Darner and run .\Install.ps1. Use F6 > Addons > Illegal Operations, select the gang and operation. Press Read Live Site before the raid, during it and while on cooldown. Read Live Gang samples every listed owner of the selected gang. Neither requires coordinates. Check ViceHook.log for RR31 progress, baseline script hashes and later script changes. The previous sample is per location in this addon session. Avoid switching save slots between samples. Other activity can also change scripts.

Unknown progress is marked with ?. Completion and successful hits are permanent stats. Neither measures remaining cooldown. The plugin never writes them. Live checks use [ViceHook](https://github.com/0x000NULL/vicehook/blob/main/docs/PLUGINS.md) and the [stat query convention](https://github.com/dimouch-design/Leonida-Map-Tracker/blob/3f260bda628bfda36998a98b679f91ceaa69fbd8/native-overlay/src/dllmain.cpp).

## Offline timer editing

Use a separate plaintext JSON export from a compatible editor. Keep your original save. No compatible import/export path has been verified for Darner. Do not rename a raw save to JSON. Python 3.10+ needs no additional packages.

    python reset.py export.json --target june
    python reset.py export.json --target kolt --output kolt-reset.json
    python reset.py export.json --target kingfishers --output fish-reset.json

The first command previews a single site. Add --output with a new .json filename to write a copy. The other commands process all five or three sites. Single-site aliases in menu order are june, brooks, stash, kingpin, cascara, fishing, sunrise and manatee.

Optional selector: close Darner and run .\Install.ps1. In F6 > Addons > Illegal Operations choose a gang and Operation, then Offline Site Export or Offline Gang Export. Use --menu instead of --target NAME in the commands above. The latest selection persists in reset-v3.txt in the addon data directory across saves. Preview before writing. Use .\Install.ps1 -Remove to uninstall the ASI. Gang actions never query coordinates. Store scanning remains separate.

Inputs may contain Enterprises.Data directly, a wrapped CodeSaveBlock or a CodeSaveBlocks list, using names or $0x keys. All selected IDs must occur exactly once. Only present attack, robbery, cooldown, recovery, recovery type and restock values are zeroed. The optional Cooldowns.CooldownGroups parallel Names and ExpireTimes layout is experimental. Only matching IDs are processed. If absent, shared cooldowns remain unverified. Unsupported layouts fail before writing. No changes to completion flags, tasks, loot, global time or store data. Actual respawn depends on game logic and has not been verified.

References for [site IDs](https://github.com/NotHGM/gta6-hash-database/blob/main/data/save/gang_operations.tsv), [timer fields](https://github.com/NexusRisen/Vice-Custom/blob/b21d3e2cce8a7c5222d2a90389e9f6806be77757/engine/worldstate.py) and [group observations](https://github.com/NotHGM/save-garage/blob/ebad89a7f68daa5a670082b6d8c63e228e199aa1/engine/gangs.py).

Run synthetic export tests with python -B -m unittest -v test_reset.

## Observations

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
    g++ -std=c++17 -O2 -static test_runtime.cpp -o test_runtime.exe
    .\test_runtime.exe
    g++ -std=c++17 -static test_live.cpp -o test_live.exe
    .\test_live.exe
    g++ -std=c++17 -static test.cpp -o test.exe
    .\test.exe "path\to\Kerosene\locations.txt"

The test loads the actual plugin with a mock API and expects marker L341 in the standard map. The SDK header is from ACDevkit/Kerosene v0.14.2-alpha, see include/LICENSE. Location data stays with the user's installation and is credited in locations.txt.
