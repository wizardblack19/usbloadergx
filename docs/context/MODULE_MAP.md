# Module Map — Where to Change What

## Root / entry

| Path | Role |
|------|------|
| `source/main.cpp` | Entry; video/MEM2/gecko; StartUp → MainMenu |
| `source/StartUpProcess.*` | Boot splash, IOS reload, mounts, config load |
| `source/menu.cpp` / `menu.h` | Top-level menu loop + GUI thread control |
| `source/sys.*` | Exit, return-to, WiiVC helpers |
| `version.txt` | Revision number (currently 1283) |

## UI

| Path | Role |
|------|------|
| `source/GUI/` | Widgets: window, button, text, browsers, grids, carousel, banner grid |
| `source/menu/GameBrowseMenu.*` | Main game browser (~2k LOC) |
| `source/prompts/` | Dialogs, progress, game window, category prompts, file browser |
| `source/themes/` | Theme load/reload, resources, theme menu |
| `source/Controls/` | DeviceHandler, PartitionHandle, WiiPointer, CThread |
| `data/images|fonts|sounds` | Default theme assets |
| `Themes/` | Bundled theme packs |

## Settings & metadata

| Path | Role |
|------|------|
| `source/settings/CSettings.*` | Global cfg load/save (~1.7k LOC) |
| `source/settings/CGameSettings.*` | Per-game overrides |
| `source/settings/CGameStatistics.*` | Play counts / favorites / ranks |
| `source/settings/CGameCategories.*` | Category filters |
| `source/settings/GameTitles.*` | Title database / cache |
| `source/settings/SettingsEnums.h` | All mode/enum constants |
| `source/settings/menus/` | Settings screens (Loader, HDD, GUI, Sound, Parental, Update, GC, …) |
| `Languages/*.lang` | gettext-style translations |

## USB / games / boot

| Path | Role |
|------|------|
| `source/usbloader/GameList.*` | Scan/filter/sort game headers |
| `source/usbloader/GameBooter.*` | Wii + GC boot orchestration (~2.2k LOC) |
| `source/usbloader/wbfs*` | Install/read games, FS backends |
| `source/usbloader/disc.*` / `apploader.*` / `wdvd.*` | Disc / DOL loading |
| `source/usbloader/NandEmu.*` / `neek.*` | EmuNAND / neek |
| `source/usbloader/MountGamePartition.*` | Choose & mount game partition |
| `source/usbloader/frag.*` / `splits.*` | Fragmentation lists / split files |
| `source/cache/` | Game header caches |
| `source/GameCube/` | GC library + DML/DEVO/NIN config structs |
| `source/Channels/` | NAND channel listing |
| `source/homebrewboot/` | Launch other DOL/ELF homebrew |
| `source/wad/` | WAD / NAND title utilities |

## Patches & cheats

| Path | Role |
|------|------|
| `source/patches/gamepatches.*` | In-game DOL / video / region patches |
| `source/patches/patchcode.*` | Ocarina / codehandler integration |
| `source/patches/wip.*` / `bca.*` | WIP / BCA code files |
| `source/patches/kirbypatch.*` | Game-specific Kirby patches |
| `source/cheats/` | Cheat UI / code handling |

## System / platform

| Path | Role |
|------|------|
| `source/system/IosLoader.*` | cIOS reload, d2x detection, MIOS versioning |
| `source/mload/` | Hermes-style modules (EHC, DIP plugins) |
| `source/libs/libruntimeiospatch/` | AHBPROT / runtime patches |
| `source/libs/libwbfs|libfat|libntfs|libext2fs` | Filesystem stacks |
| `source/memory/` | MEM2 helpers |
| `source/video.*` / `audio.*` / `input.*` / `wpad.*` | AV + controllers |
| `source/gecko.*` | USB Gecko logging |

## Network / XML

| Path | Role |
|------|------|
| `source/network/` | HTTPS, DNS, updates, cover download, Wiinnertag |
| `source/xml/` | GameTDB / pugixml |
| `source/banner/` / `source/SystemMenu/` | Banner animation / System Menu resources |
| `source/BoxCover/` / `ImageOperations/` | Cover loading / image processing |
| `source/SoundOperations/` | SFX / BGM player |
| `source/FileOperations/` | Path helpers, dir listing |
| `source/utils/` | String tools, timers, minizip, threaded tasks |

## Build / packaging

| Path | Role |
|------|------|
| `Makefile` | Targets: build, release, channel, lang, theme, zip, deploy |
| `filelist.sh` / `makexml.sh` | Generate embedded resource / meta helpers |
| `Dockerfile` / `.devcontainer/` | devkitPPC 20250527 |
| `.github/workflows/main.yml` | CI `make release -j2` |
| `HBC/` | `boot.dol` packaging meta/icon for Homebrew Channel |
| `portlibs/` | Prebuilt wolfSSL and friends |

## Quick “I want to change X” index

| Goal | Start here |
|------|------------|
| New global setting | `CSettings` + `SettingsEnums` + relevant `*SM.cpp` + language strings |
| New per-game option | `CGameSettings` + `GameLoadSM` / `GCGameLoadSM` |
| Browser UX | `GameBrowseMenu` + `GUI/gui_game*` |
| Boot bug (Wii) | `GameBooter::BootGame` + `patches/` |
| Boot bug (GC) | `BootNintendont` / `BootDevolution` / `BootDIOSMIOS` |
| Partition / FS crash | `DeviceHandler`, `PartitionHandle`, `wbfs_*`, recent NTFS commits |
| Covers / titles download | `network/ImageDownloader`, `update`, `xml/GameTDB` |
| Theme asset | `data/` + `Themes/` + `updatetheme.sh` |
| Translation | `Languages/*.lang` + `language/` |
