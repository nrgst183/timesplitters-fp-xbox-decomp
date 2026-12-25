# Changelog

Each entry is an accepted state that was published here. [How a state is accepted](docs/VERIFICATION.md#how-a-state-is-accepted) explains what that means.

## 2026-12-25, third update

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,183 (97.1%) | 10,195 (97.2%) | +12 |
| Matching bytes | 3,045,412 (87.7%) | 3,068,763 (88.4%) | +23,351 |
| Tested, not matching | 17 | 17 | 0 |
| Written, not verified | 224 | 212 | -12 |
| Not written | 64 | 64 | 0 |

No match was lost, and the totals are unchanged. FESL has not been started: 0 of 891 functions.

**New matches**

- `0x94A00`, `0x11BCD0`, `0x12BDC0`, `0x15F8C0`, `0x1719E0`, `0x175910`, `0x186990`, `0x21C580`, `0x28AAA0`, `0x2A7F30`, `0x2DCFD0` and `0x31F950`. The largest are `0x2DCFD0` (7,656 bytes, `src/l/padPicture.c`), `0x186990` (3,049, `src/f/pools.c`) and `0x28AAA0` (2,893, `src/k/boss1.c`).

**Data**

- 27 variables in 14 files started with 0 in our source and with another value in the original. The functions that use them matched all the same, so nothing had reported it. They are corrected, and all 1,028 definitions with a known address now agree with the original.
- Many tables have their true length, for example `g_stages[88]` and `word_524F58[80]`. 22 objects that had been declared as several variables are one again. The new `include/gamedata.h` declares tables that only other data point to.
- New: [Build readiness](docs/BUILD_READINESS.md), what is missing before anything can be linked.

**Corrections**

- [Known deviations](docs/KNOWN_DEVIATIONS.md): `0x11BCD0`, `0x12BDC0` and `0x175910` are gone because they match, `0x1FE500` because its products now have the original's order. `0x777E0`, `0xC66F0` and `0x1028E0` were missing from the list. They are not new.
- [Quirks](docs/QUIRKS.md): `0x25FB70` and `0x24F010` were added.
- `editorObjectModel` is now `editorObjectColour`: it returns a colour.

**Tools**

- `check.py`: a compiler that fails without a message is reported as an error. Before, its functions were only missing from the result.
- `check.py`: faster over the whole source, because headers are read once.

**Documents**

- [How to get a match](docs/MATCHING_GUIDE.md#measured-behaviour) has a section on compiler behaviour that was measured on matching functions. [References](docs/REFERENCES.md#compiler-research) says which outside research it was compared with, and what did not hold.
- [Contributing](CONTRIBUTING.md) explains more clearly how to claim a function.

## 2026-12-25, second update

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,164 (96.9%) | 10,183 (97.1%) | +19 |
| Matching bytes | 3,009,250 (86.7%) | 3,045,412 (87.7%) | +36,162 |
| Tested, not matching | 17 | 17 | 0 |
| Written, not verified | 243 | 224 | -19 |
| Not written | 64 | 64 | 0 |

No match was lost, and the totals are unchanged. FESL has not been started: 0 of 891 functions.

**New matches**

- 19 functions. The largest are `0x1DAAB0` (10,605 bytes, `src/g/scripts1D5.c`), `0x18B790` (6,300, `src/f/flyer.c`), `0x341F30` (4,136, `src/h/screenText.c`), `0xE5E60` (3,280, `src/d/projmove.cpp`) and `0x34C0F0` (2,395, `src/h/gunScreen.c`).

**Names**

- About 40 fields and 5 types have names whose words come from the debugging information of a published *TimeSplitters 2* demo, for example `closestLight`, `windSensitivity` and `PatrolRoute`. Each was checked against our own executable, and some are marked as guesses. [References](docs/REFERENCES.md#what-outside-work-has-contributed) lists them with the evidence. They change no compiled code, and no match rests on them.

**Corrections**

- [Known deviations](docs/KNOWN_DEVIATIONS.md): `0x18B790` is gone because it matches. `0x251450` was added; its difference concerns invalid numbers only.

**Tools**

- `check.py`: the full run now needs `--all`. Without a name and without `--all` it does nothing and says so, with exit code 2. Unknown options are refused.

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
