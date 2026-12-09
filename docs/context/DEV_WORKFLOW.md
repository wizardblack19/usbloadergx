# Development Workflow

## Toolchain

- **Required:** `DEVKITPPC` (devkitPro Wii rules)
- **Container:** `devkitpro/devkitppc:20250527` (CI + Dockerfile + devcontainer)
- **Host libs:** `portlibs/` (wolfSSL, etc.) linked via Makefile `LIBDIRS`

## Common make targets

| Target | Effect |
|--------|--------|
| `make` / `make build` | Compile `boot.dol` / `boot.elf` |
| `make release` | Release flags; official origin tags `GITRELEASE` |
| `make channel` | Defines `FULLCHANNEL` |
| `make zip` | Package `usbloader_gx.zip` |
| `make lang` | Language-related build steps |
| `make theme` | Theme packaging helpers |
| `make clean` | Clean build dir |

CI (`.github/workflows/main.yml`):

- Triggers: push/PR (ignores most markdown/HBC/Languages-only noise) + `workflow_dispatch`
- Job: `make release -j2` inside devkitPPC container
- Optional artifact upload when repo var `ALLOW_UPLOADS=true`

## Versioning

- User-facing revision in `version.txt` (integer, currently **1283**)
- Shown in UI via `LOADER_REV` / `GIT_VER` from generated `version.h`
- Upstream bumps revision in dedicated commits (`Increased version to NNNN`)

## Debug

- USB Gecko: `InitGecko` + `USBGeckoOutput` redirect stdout/stderr
- `gprintf` used heavily in startup / boot paths
- Build keeps `-ggdb`; debug ELF can be CI-uploaded as `boot.elf`

## Local iteration tips

1. Prefer editing one subsystem at a time (boot vs GUI vs storage).
2. After settings key changes, ensure Load + Save + UI + language strings stay in sync.
3. Header cache version: `GAME_HEADER_CACHE_VERSION` in `cache/cache.hpp` (tied to 1282+); bump if cache layout changes.
4. Resource embeds: changing `data/` may require `filelist.sh` / rebuild of generated lists.
5. Do not strip “Unofficial” tagging unless building from official `wiidev/usbloadergx` origin with `BUILDMODE=release`.

## Branch / PR convention (this agent)

- Feature branches: `cursor/<descriptive-name>-df63`
- Base: `enhanced`
- Prefer ManagePullRequest tool for PR create/update
- Push with `git push -u origin <branch>`

## Hardware / test reality

Full verification needs real Wii or vWii:

- cIOS slots 248–251 (bases 38/56/57/58) per README
- USB HDD/SSD + SD configurations
- Optional Nintendont for GC
- WiiVC inject path forces `SDMode`

In this cloud VM we can compile-check when toolchain is present; runtime validation is hardware-bound.
