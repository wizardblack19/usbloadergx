# Architecture

## Layers

```
┌─────────────────────────────────────────────────────────┐
│  UI / Menus (libwiigui-derived)                         │
│  GUI/, menu/, prompts/, settings/menus/, themes/        │
├─────────────────────────────────────────────────────────┤
│  Domain services                                        │
│  GameList, GameTitles, categories, statistics, cache    │
│  network (HTTPS, update, ImageDownloader, Wiinnertag)   │
├─────────────────────────────────────────────────────────┤
│  Boot / loaders                                         │
│  GameBooter, apploader, disc, NandEmu, neek, homebrew   │
│  GameCube: NIN / DEVO / DML configs                     │
├─────────────────────────────────────────────────────────┤
│  Storage                                                │
│  DeviceHandler, PartitionHandle, WBFS backends, FAT/NTFS│
│  FileOperations, splits, frag lists                     │
├─────────────────────────────────────────────────────────┤
│  System / IOS                                           │
│  IosLoader, mload modules, runtimeiospatch, sys, video  │
│  patches/ (game DOL patches, Ocarina, WIP, BCA)         │
└─────────────────────────────────────────────────────────┘
```

## Startup sequence (critical path)

Entry: `source/main.cpp` → `StartUpProcess::Run` (`StartUpProcess.cpp`).

1. Parse argv (HBC path, USB port, `-ios=`, quick-boot game ID args).
2. Detect bad Priiloader boot → redirect to System Menu / UNEO guidance.
3. Patch AHBPROT + runtime IOS (vWii-aware); collect NAND titles + d2x info.
4. Optionally reload BootIOS / LoaderIOS (cIOS).
5. USB spin-up (≤20s, cancel / SD-mode) then `DeviceHandler` mounts.
6. Load configs: `Settings`, language, `GameSettings`, stats, categories, titles.
7. Remount under user LoaderIOS if needed; mount game partition(s).
8. Finalize GUI theme; enter `MainMenu(MENU_DISCLIST)` unless quick-boot.

## Menu state machine

`MainMenu` in `menu.cpp` / `menu.h`:

- `MENU_DISCLIST` → `GameBrowseMenu`
- `MENU_SETTINGS` → `GlobalSettings`
- `MENU_GAME_SETTINGS` → per-game menus
- `MENU_HOMEBREWBROWSE` / `BOOTHOMEBREW`
- `MENU_THEMEMENU`
- `MENU_EXIT`

GUI thread: `HaltGui` / `ResumeGui` around structural UI mutations.

## Game list pipeline

`GameList` (`usbloader/GameList.*`):

1. `ReadGameList` — scan partitions / caches → `FullGameList`
2. `EnabledList` / `FilterList` — apply `LoaderMode`, categories, search
3. `SortList` — ABC / playcount / ranking / favorite / players
4. Views bind to `FilteredList` (list, grid, carousel, banner grid)

`LoaderMode` bits (`SettingsEnums.h`): Wii / NAND / EmuNAND / GC / ALL.

## Boot pipeline

`GameBooter::BootGame` / `BootGCMode`:

1. Resolve per-game settings (`GameSettings`) with inherit/global fallbacks.
2. Setup NAND emu / alt-DOL / disc / frag list as needed.
3. Apply video / language / Ocarina / WIP / BCA / game-specific patches.
4. Shut down devices / GUI; jump to entrypoint.

GC paths:

- `BootNintendont` — primary modern path
- `BootDevolution`
- `BootDIOSMIOS` — MIOS / DM / DML / QuadForce variants
- `BootNeek` — neek2o-style EmuNAND boot

## Storage abstraction

`DeviceHandler` maps logical devices `sd`, `usb1`…`usb8`.

WBFS interface hierarchy under `usbloader/wbfs/`:

- `wbfs_base` → `wbfs_wbfs` (native WBFS), `wbfs_fat` (FAT files), NTFS/EXT variants

Recent focus (r1282–1283): partition detection, NTFS crash fixes, partition size handling.

## Settings model

- Global: singleton `CSettings Settings` ← `GXGlobal.cfg`
- Per-game: `CGameSettings` ← `GXGameSettings.cfg`
- Enums + inherit/`AUTO` semantics: `SettingsEnums.h`
- Settings UI: subclasses of `SettingsMenu` / `FlyingButtonsMenu` under `settings/menus/`

## Networking

- `https.c` + wolfSSL (`-DWOLFSSL_USER_SETTINGS`)
- Updates, cover/banner downloads, GameTDB, language packs, Wiinnertag
- Proxy fields on `CSettings`

## Memory / video

- MEM2 arena init early (`MEM2_init(48)`)
- Framebuffers in MEM1
- FreeTypeGX fonts; theme resources via `Resources` / `filelist` generated scripts
