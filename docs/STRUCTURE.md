# Project structure

| Folder | Contents |
|---|---|
| `src/` | the reconstructed source, by area of the executable |
| `include/` | shared types, globals and prototypes |
| `config/` | addresses, names, and the lists the tools check against |
| `standins/fesl/` | takes the place of the FESL library in the normal local build: always "no connection". Not a reconstruction, never compared or counted |
| `tools/` | comparing, testing, counting and linking |
| `tests/match/` | small functions that `tools/check.py` has to judge in a known way |
| `tests/diff/` | small functions with a planted mistake, for `tools/difftest.py --selftest` |
| `docs/` | documentation |
| `orig/`, `build/` | your executable, and output of the tools. Both ignored by Git |

## Source

The one-letter folders are ranges of addresses, not modules of the game. They were a way to divide the executable, and files that turned out to belong together were merged across them. Files are grouped so that functions which share private state or a private calling convention stand together. Where the executable names an original source file, in the text of a check for example, a comment says so.

| Folder | Mostly addresses | Mostly contains |
|---|---|---|
| `src/a` | 0x012000–0x03FFFF | drawing primitives, files, sound, online services |
| `src/b` | 0x040000–0x07FFFF | collision geometry, animation, text files, menus |
| `src/c` | 0x080000–0x0DFFFF | rooms, props, players, menu styles |
| `src/d` | 0x0E0000–0x13FFFF | projectiles, particles and effects, glass, HUD |
| `src/e` | 0x140000–0x17FFFF | mathematics, physics, characters, objectives |
| `src/f` | 0x180000–0x1BFFFF | weapons, front end, saved data, online screens |
| `src/g` | 0x1C0000–0x1FFFFF | levels, unlocks, visibility, level scripts |
| `src/i` | 0x200000–0x23FFFF | level scripts, game modes, mission objectives |
| `src/j` | 0x240000–0x27FFFF | props with behaviour, turrets, vehicles, character scripts |
| `src/k` | 0x280000–0x2BFFFF | bosses and larger scripted encounters |
| `src/l` | 0x2C0000–0x2FFFFF | setup, pause and gallery menus |
| `src/m` | 0x300000–0x33FFFF | the map maker |
| `src/h` | 0x340000–0x37FFFF | networking, overlays |
| `src/n` | 0x380000 and up | static initialisers of global C++ objects |
| `src/game` | | a few files that several areas share |
| `src/fesl` | 0x3A9CB0–0x3C837C, and start functions behind it | EA's FESL network library. Its headers are in `include/fesl`. Counted separately, and [not covered by the license](../LICENSE.md) |

A first line such as `/* flags: /GX */` adds compiler flags for that file. `tools/check.py` holds the common ones.

## Configuration

| File | Contents |
|---|---|
| `functions.csv` | every known function of the executable: address, size, kind (`game`, `library`, `fesl`, `part` for a piece of another function, `candidate`), state, and our name and file |
| `matched.csv` | the accepted matches, each with the hash of its code |
| `equivalent.csv` | functions that do not match but passed the differential tests, tied to the exact code that was tested |
| `symbols.txt`, `symbols/*.txt` | addresses of names that do not carry their own. `xdk.txt` holds names of SDK functions that were identified in the executable |
| `aliases.csv`, `shared.csv` | two special cases, each with its evidence: destructors the linker merged, and inline functions that several files emit |
| `data_pointers.csv` | words in the game's data that are pointers, or are not, although their type does not say so. Places and reasons, no values |
| `matched_fesl.csv` | the same as `matched.csv`, for the FESL library |
| `not_counted.csv` | functions with identical bytes that are not counted as matches, with the reason. Currently empty |
| `fesl.csv`, `fesl_borders.csv` | the functions of FESL, their files as far as the original shows them, and where they begin and end |
| `linkaudit_known.csv` | places that `linkaudit.py` cannot decide, each with its reason |
| `audit_functions.csv` | where the list of functions used by `linkaudit.py` differs from `functions.csv` |
| `sdk.csv` | hashes of the SDK files a program is built with |
| `target.json` | the executable this project targets |
| `progress.json` | the accepted figures behind the table in the README |

## Names

- `sub_62510`, `dword_6D7880`, `byte_`, `flt_` and similar carry their address. The tools resolve them without a symbol file.
- `unk4C` is a field at offset 0x4C whose meaning is not known.
- `(?)` or "guess" in a comment marks something that is not established.
- `NONMATCHING` starts the comment of a function whose code differs from the original.
- The executable names the FESL library, a few of its classes, some source files and some members. Most of its names here are ours, see [References](REFERENCES.md#names-of-the-fesl-library).

Some comments mention "made-up valid records" or "planted mistakes". They describe tests made while the function was written: runs on constructed game data, and deliberate errors that show whether such a run would notice a difference. The scripts for them are not part of this repository, so treat these remarks as notes and not as a recorded verdict. The recorded verdicts are in `config/equivalent.csv`.
