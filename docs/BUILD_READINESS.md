# Build readiness

How far the project is from a program that can be linked and started. State of 2026-12-25.

**There is no build.** Nothing has been linked, and no reconstructed code has run in the game or on a console. This page is separate from the matching figures on purpose: the two answer different questions and are never combined.

## Matching is not building

| Question | What answers it |
|---|---|
| Is our code the original's code? | matching: 10,195 of 10,488 functions, 88.4% of the bytes |
| Does code that does not match behave the same? | tests: 17 functions passed. For 212 others it is not established |
| Can it be linked and started? | this page |

A function that does not match can still be linked, so the missing matches are not what stands in the way. The other way round, a matching function says nothing about the data it uses: its bytes are the same whether a variable starts with the right value or not.

## Code

| | |
|---|---|
| Functions of the game with source | 10,424 of 10,488, 3,471,136 of 3,472,456 bytes |
| Without source | 64 entries, 1,320 bytes |
| Of those, called by our source as game code | one: `0x245C0`, 434 bytes |
| Functions called under a name that differs from the one in their definition | 12 names left |

Most of the other 63 entries are a few bytes long and lie among library code or inside other functions. Whether they belong to the game at all is being reviewed one by one. Until that is settled they stay in the total.

## Global data

This is the largest gap. Most variables are only declared, not defined: our source names **3,534 variables that no file defines**.

The executable's `.data` section holds 615,056 bytes with an initial value:

| Bytes | Share | State |
|---:|---:|---|
| 294 | <0.1% | defined in our source with their value |
| 571,083 | 92.9% | size known, value **not** reconstructed |
| 27,323 | 4.4% | a name, but no known size |
| 15,652 | 2.5% | belongs to libraries, or is a constant that the compiler writes itself |
| 704 | 0.1% | nothing refers to it |

- **A known size is not a known value.** It means that we know where an object ends, and usually what it is made of, such as a table of 66 weapons. The numbers in it are not in this repository.
- For about 30,000 of the bytes with a known size, the size rests on a single sign.
- About 30% of the 571,083 bytes lies in objects that no code of ours names, because only other tables point to them. `include/gamedata.h` declares most of these.
- `.rdata`, another 273,192 bytes of constants and texts, is not part of this table.
- The tables hold thousands of pointers to functions and to other data. They have to be written as names, because the addresses change when anything moves.

How the game's own tables should be handled is undecided. Extracted data does not belong in this repository, see [LEGAL.md](LEGAL.md).

### Initial values

All definitions in our source that have a known address were compared with the original: 1,028 definitions at 977 addresses, 1,168,639 bytes, most of them zero. All are the same.

Before that, 27 variables in 14 files were wrong: they started with 0 in our source and with something else in the original. Every function that uses them matched all the same. They are corrected.

`tools/check.py` cannot find this kind of mistake: it compares variables that have an initial value in our source, but not those without one. See [VERIFICATION.md](VERIFICATION.md#initial-values).

## Libraries

- **SDK and C runtime.** Our source calls about 300 functions of eight SDK libraries. They come from the SDK, which everybody has to supply. The retail executable was linked with later fixes of five of them than the SDK 5849 examined here has. At most 74 library functions differ, one of which our source calls directly (`D3DDevice_Swap`). A working program should be possible with either, an identical one is not.
- **FESL.** Our source calls 77 functions of EA's network library. The library has 891 functions, and neither source nor a library file for it exists here. It blocks a complete program. Stand-ins might do for one without online play. FESL is planned as the last step, see the [roadmap](ROADMAP.md#4-decompile-fesl).

## What stands in the way

| Obstacle | Effect |
|---|---|
| 3,534 variables without a definition | no link |
| 77 FESL functions | no link |
| `0x245C0`, and 12 names that differ | no link |
| pointers in tables that are not yet names | it links, but would not start |
| values not reconstructed, objects with an uncertain size | it links, but would go wrong |
| code that relies on what lies behind an object in memory | possibly wrong, not fully known |
| start-up code, sections and header of the executable | nothing done yet |
| behaviour of the functions that do not match | uncertain |

These are only the obstacles that are known. Others will show when something is linked for the first time.
