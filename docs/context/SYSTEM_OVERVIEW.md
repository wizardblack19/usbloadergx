# System Overview — USB Loader GX

## Product

USB Loader GX is a Wii / vWii homebrew loader that:

- Lists and boots **Wii** games from USB/SD (WBFS / FAT / NTFS / EXT)
- Lists and boots **GameCube** games via **Nintendont**, **Devolution**, or **DIOS MIOS / DM Lite / QuadForce**
- Browses **NAND** and **EmuNAND** channels
- Installs disc dumps, applies cheats (Ocarina), themes, covers, GameTDB titles
- Supports Wii U vWii (including injected VC path with SD mode)

Upstream: https://github.com/wiidev/usbloadergx  
This workspace fork: https://github.com/wizardblack19/usbloadergx  

## High-level runtime flow

```
main()
  MagicPatches / InitVideo / MEM2 / Gecko
  StartUpProcess::Run()
    → IOS / AHBPROT / pads
    → USB spin-up + DeviceHandler mount (SD/USB)
    → Load GXGlobal.cfg + game settings/stats/categories/titles
    → Mount game partitions, build GameList (cache optional)
    → Theme + optional quick-boot / autoboot disc
  MainMenu(MENU_DISCLIST)
    → GameBrowseMenu (list/grid/carousel/banner)
    → Settings / Theme / Homebrew menus
    → GameBooter::BootGame / BootGCMode
```

## Primary user-facing surfaces

| Surface | Code |
|---------|------|
| Disc / game browser | `source/menu/GameBrowseMenu.*` |
| Global settings hub | `source/settings/menus/GlobalSettings.*` |
| Per-game settings | `source/settings/menus/GameSettingsMenu.*`, `GameLoadSM.*`, `GCGameLoadSM.*` |
| Game launch prompts | `source/prompts/GameWindow.*`, `BannerWindow.*` |
| Themes | `source/themes/*`, `Themes/` assets |
| Updates / downloads | `source/network/*`, `settings/menus/UpdateSM.*` |

## Config & cache on device

Under `apps/usbloader_gx/` (or boot path) typically:

| File | Role |
|------|------|
| `GXGlobal.cfg` | Global settings (`CSettings`) |
| `GXGameSettings.cfg` | Per-game overrides (`CGameSettings`) |
| Game statistics / categories | `CGameStatistics`, `CGameCategories` |
| Title cache | `titlestxt_path` / GameTDB XML |
| Header caches | `WII.cache`, `GAMECUBE.cache`, `EMUNAND.cache` (`cache/`) |

## External dependencies (runtime)

- **d2x cIOS** (slots 248–251 recommended in README) or IOS58 + AHB access
- Optional: Nintendont / Devolution / DIOS MIOS loaders
- Optional: UNEO forwarder channel (`Return To`)
- Network: GameTDB, covers, cheats, language packs (HTTPS via wolfSSL)

## Scale

- ~100k+ lines under `source/` (C/C++)
- ~173 `.cpp`, ~50 `.c`, ~182 headers
- GUI forked from LibWiiGui (heavily extended)
- Build: `make` / `make release` / `make zip` with `devkitpro/devkitppc:20250527`
