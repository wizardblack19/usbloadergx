# Improvement Areas (Working Backlog Seeds)

Fork is **byte-identical** to upstream `wiidev/usbloadergx` `enhanced` @ r1283.  
Improvements can be local experiments, cherry-picks from open upstream PRs, or new work.

## Themes from recent upstream commits (r1280–1283)

- Partition detection / size handling / NTFS stability
- GUI gating until caching finishes
- Controller syncing, Wiimote speaker/motor options
- Video width / 480p / game-specific patches (Just Dance, Kirby, RE4, SD-card playability)
- Update menu UX
- Translation refreshes

## Open upstream PR themes (wiidev, sample)

Useful as inspiration / cherry-pick candidates (verify before merging):

| # | Theme |
|---|--------|
| 67 | Create Wii Menu Channel for Wii/GC games |
| 66 | Banner pane handling fix |
| 65 | Riivolution packs via RiftWii |
| 64 | WiiLink WFC private server option |
| 62 | Brawl SD driver bypass (reference; incomplete) |
| 58 | Duplicate games with different IDs for cheats |
| 57 | IOS reload on USB1 load fix |
| 55 | Game renaming QOL |
| 51 | MemCardPRO GC GameID |
| 52–50 | Patch / translation updates |

## Candidate improvement buckets for this fork

### A. Stability / storage

- Harden partition enumeration edge cases
- Clearer errors when NTFS/EXT mounts fail
- SD-mode + large library performance (cache already present)

### B. Boot compatibility

- Track game-specific patch requests carefully
- Nintendont option surface vs new Nintendont features
- USB1 / IOS reload edge cases (see PR 57)

### C. UX / QOL

- Game rename (PR 55)
- Search / category / filter clarity
- Update flow and custom URL validation
- Parental / godmode flows

### D. Network / metadata

- GameTDB / cover mirror resilience
- Proxy UX
- Private server options (WiiLink, etc.)

### E. Maintainability (dev-facing)

- Document modules (this context set)
- Reduce duplication between GC boot paths
- Safer settings parse (unknown keys, migration)

### F. Platform

- vWii / WiiVC inject path polish
- Dual-USB port behavior messaging

## Selection rule for upcoming sessions

When the user picks a feature:

1. Log it in `SESSION_LOG.md`
2. Point to exact files from `MODULE_MAP.md`
3. Prefer smallest vertical slice that compiles
4. Add/adjust english.lang if UI strings change
5. Only bump `version.txt` when agreed for a release-like build
