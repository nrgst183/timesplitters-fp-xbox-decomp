# Changelog

Each entry is an accepted state that was published here. [How a state is accepted](docs/VERIFICATION.md#how-a-state-is-accepted) explains what that means.

## 2026-12-25, fourth update

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,195 | 10,200 | +5 |
| Matching bytes | 3,068,763 | 3,073,045 | +4,282, of which 4,076 are new matches |
| Tested, not matching | 17 | 17 | 0 |
| Written, not verified | 212 | 210 | -2 |
| Not written | 64 | 1 | -63, of which 62 are the new basis |
| Total functions | 10,488 | 10,428 | -60, new basis |
| Total bytes | 3,472,456 | 3,471,996 | -460, new basis |

No match was lost. FESL has not been started: 0 of 895 functions.

**New basis: this part is not progress**

The list of the game's functions was reviewed entry by entry, by two independent counts that agree to the byte. The evidence is in the original executable.

- 62 entries were not functions of the game. 48 are library code of Microsoft, for example kernel stubs of 6 bytes. 4 belong to FESL. 10 are parts of other functions, such as one case of a `switch`, and their bytes now belong to the function that holds them. None of the 62 was a match.
- Two functions of the game were on no list: `0x1B1CE0` and `0x372070`.
- Eight functions have a corrected size. Some of them gained the bytes of a part.

| Step | Functions | Bytes | Matching functions | Matching bytes |
|---|---:|---:|---:|---:|
| Previous state, old basis | 10,488 | 3,472,456 | 10,195 (97.21%) | 3,068,763 (88.37%) |
| Without the 62 entries, and sizes of two functions corrected | 10,426 | 3,471,819 | 10,195 (97.78%) | 3,068,964 (88.40%) |
| With the two missing functions and three more sizes | 10,428 | 3,471,996 | 10,195 (97.77%) | 3,068,969 (88.39%) |
| **With the five new matches** | 10,428 | 3,471,996 | **10,200 (97.81%)** | **3,073,045 (88.51%)** |

So the review alone moved the share of functions by 0.56 points and the share of bytes by 0.02. The new matches moved them by 0.05 and 0.12. The figures of earlier entries stay as they were published, on the basis of 10,488.

**New matches**

- `0x1134D0` (2,910 bytes, `src/d/tracked.c`), `0x4B7E0` (560, `src/b/geometry.c`), `0x245C0` (474, `src/a/copy.c`), `0x1B1CE0` (104, `src/f/screenHandlers.c`) and `0x372070` (28, `src/h/hackScreens.c`).
- `0x245C0` is hand-written assembly in the original and here. It has the form of a copy routine that AMD published, see [References](docs/REFERENCES.md#what-outside-work-has-contributed).

**Milestones**

- Every known function of the game has been written. `0x32830`, which is still counted as not written, is a loop over constructors that the compiler produces by itself.
- All source files link into one program for the first time, see [Build readiness](docs/BUILD_READINESS.md). Whether it runs has not been verified for this state. The link has a [known fault](docs/BUILD_READINESS.md#what-has-been-shown): it uses the multithreaded C runtime, retail the single-threaded one.

**Tools**

- New: `gendata.py` makes the game's initial data from your own executable at build time, `link.py` links the program, `test_gendata.py` checks the data and plants errors in it. `standins/fesl` takes the place of the FESL library in such a build. It is not a reconstruction and counts for nothing. [How to build](docs/SETUP.md#building-a-program).
- `check.py` now also compares variables without an initial value, which start with 0.
- `config/functions.csv` has a new kind, `part`, for the ten entries that lie inside other functions.

**Source**

- `src/l/unlockScreens.c` is now part of `src/l/setupMenu.c`: its functions use the same private data.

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
