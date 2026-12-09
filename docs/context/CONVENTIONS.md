# Conventions & Pitfalls

## Code style (observed)

- Mixed C and C++ (GUI/settings C++; low-level disc/WBFS/IOS often C)
- Headers often use `#ifndef` guards; some `hpp` for C++-only
- Global singletons: `Settings`, `gameList`, GUI globals in `menu.cpp`
- Copyright headers vary (Dimok / Cyan / blackb0x / USB Loader GX Team)
- Prefer matching nearby file style over reformatting

## Settings patterns

1. Add field to `CSettings` or `CGameSettings`
2. Default in `SetDefault()`
3. Parse in `SetSetting` / load path; write in `Save()`
4. Expose in the correct `settings/menus/*SM.cpp`
5. Add `Languages/english.lang` (+ others if shipping complete)
6. Use `INHERIT` / `AUTO` from `SettingsEnums.h` for per-game overrides

## GUI thread safety

- Always `HaltGui()` before mutating window hierarchy; `ResumeGui()` after
- Do not block the GUI thread with long USB/network work without progress UI
- Progress: `prompts/ProgressWindow.*`

## IOS / boot safety

- Never assume a specific cIOS slot without reading `Settings.LoaderIOS` / `cios` / `AutoIOS`
- Distinguish **Loader IOS** (app) vs **Game IOS** (per-game)
- vWii / WiiVC: `isWiiVC` disables USB mounts and forces SD mode — guard USB-only features
- After IOS reload, remount via `DeviceHandler` carefully (see StartUpProcess remount path)

## Storage safety

- Multiple partitions: `MultiplePartitions`, `USBPort` (0/1/2)
- Path prefixes: `sd:`, `usb1:` … — use DeviceHandler helpers
- NTFS/EXT historically crash-prone; recent fixes exist — regression-test when touching partition code
- Encrypted / weird MBR-less drives: code has special cases; don’t remove without understanding

## Patches

- Game-specific patches live under `patches/` — prefer extending existing tables over ad-hoc forks in GameBooter
- Ocarina codes: binary + text paths (`Cheatcodespath`, `TxtCheatcodespath`)
- Japanese GC patching was aligned with Wii path recently — keep parity if touching region patches

## Localization

- User-visible strings: `tr("...")` via gettext wrappers (`language/gettext`)
- Never hardcode new menu strings without lang entries when shipping

## Build flags

| Flag | Meaning |
|------|---------|
| `NDEBUG` | Always on in Makefile CFLAGS |
| `GITRELEASE` | Official release build from wiidev origin |
| `FULLCHANNEL` | Channel build mode |
| `WOLFSSL_USER_SETTINGS` | Custom TLS config |

## What not to do casually

- Mass renames of LibWiiGui classes
- Changing WBFS on-disk format without migration story
- Bumping cache version without invalidating old caches cleanly
- Shipping secrets / absolute machine paths
- Claiming hardware behavior without code evidence or user report
