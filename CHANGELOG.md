# Changelog

Each entry is an accepted state that was published here. [How a state is accepted](docs/VERIFICATION.md#how-a-state-is-accepted) explains what that means.

## 2026-12-25

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,107 (96.4%) | 10,164 (96.9%) | +57 |
| Matching bytes | 2,897,019 (83.4%) | 3,009,250 (86.7%) | +112,231 |
| Tested, not matching | 22 | 17 | -5 |
| Written, not verified | 295 | 243 | -52 |
| Not written | 64 | 64 | 0 |

No match was lost. FESL has not been started: 0 of 891 functions.

**New matches**

- 57 functions. The largest are `0x26EFC0` (10,564 bytes, `src/j/patrol26.c`), `0x28FE30` (9,716, `src/k/arena28E.c`), `0x30DE40` (8,892, `src/m/mapDraw.c`), `0x284A00` (6,048, `src/k/bossreact.c`) and `0x184850` (5,515, `src/f/pools.c`).
- `0x70410` in `src/b/menu.c`, the first screens, is now complete. The publisher's film, chosen by language, was missing before.
- Six functions that had only passed differential tests now match: `0x55F50`, `0x87BB0`, `0x1536E0`, `0x178EB0`, `0x353160` and `0x3675E0`. `0x486C0` is new among the tested ones.

**Corrections**

- [Known deviations](docs/KNOWN_DEVIATIONS.md): `0x13EB0`, `0xABF70` and `0x70410` are gone because they match. `0x181D40` is gone because it now adds in the original's order, though it does not match yet. `0x18B790` was added; its difference concerns invalid numbers only.
- The original end of `0x70410` is 40 bytes further on than recorded, so the total of known game code grew from 3,472,416 to 3,472,456 bytes.
- [Quirks](docs/QUIRKS.md): `0x232270` was added.

**Tools**

- `difftest.py`: an unexpected failure of the tester ends as `INCOMPLETE` and can no longer be taken for `DIFFERENT`. Runs in which made-up code changes itself are reported separately.
- `check.py`: an inline function that several files emit is judged even when none of its copies matches.

## 2026-12-24

First public state: 10,107 of 10,488 game functions and 2,897,019 of 3,472,416 bytes matching.
