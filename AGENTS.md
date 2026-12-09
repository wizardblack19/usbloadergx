# AGENTS.md — USB Loader GX

Briefing for coding agents working in this repository.

## What this is

**USB Loader GX** (rev **1283**): Wii/vWii homebrew loader for Wii/GameCube games, NAND/EmuNAND channels, cheats, themes, and related tools.  
Stack: **C/C++**, **devkitPPC** / **libogc**, GUI derived from LibWiiGui.

- Default branch: `enhanced`
- Upstream: `wiidev/usbloadergx`
- Build: `make release` (CI image `devkitpro/devkitppc:20250527`)

## Deeper context

Shared notes (keep in sync when architecture knowledge changes):

- [`docs/context/SYSTEM_OVERVIEW.md`](docs/context/SYSTEM_OVERVIEW.md)
- [`docs/context/ARCHITECTURE.md`](docs/context/ARCHITECTURE.md)
- [`docs/context/MODULE_MAP.md`](docs/context/MODULE_MAP.md)
- [`docs/context/DEV_WORKFLOW.md`](docs/context/DEV_WORKFLOW.md)
- [`docs/context/CONVENTIONS.md`](docs/context/CONVENTIONS.md)
- [`docs/context/IMPROVEMENT_AREAS.md`](docs/context/IMPROVEMENT_AREAS.md)

## Critical entry points

| Concern | Location |
|---------|----------|
| `main` / boot | `source/main.cpp`, `source/StartUpProcess.cpp` |
| Main UI loop | `source/menu.cpp`, `source/menu/GameBrowseMenu.cpp` |
| Global settings | `source/settings/CSettings.cpp`, `SettingsEnums.h` |
| Boot games | `source/usbloader/GameBooter.cpp` |
| Devices / FS | `source/Controls/DeviceHandler.*`, `source/usbloader/wbfs/` |
| IOS | `source/system/IosLoader.*` |

## Rules of thumb

1. Match existing style; avoid drive-by refactors.
2. New user-visible strings → `Languages/english.lang` (+ others when shipping complete).
3. Settings changes need Load + Save + UI menu wiring.
4. Respect `HaltGui` / `ResumeGui` when mutating GUI trees.
5. Guard USB-only features when `isWiiVC` / `Settings.SDMode` apply.
6. Bump `version.txt` only for intentional revision releases.
7. Prefer small PRs against `enhanced`.

## Config files on device

`GXGlobal.cfg`, `GXGameSettings.cfg`, title caches, and `WII.cache` / `GAMECUBE.cache` / `EMUNAND.cache` under the loader path (usually `apps/usbloader_gx/`).
