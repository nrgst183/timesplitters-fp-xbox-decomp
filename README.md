# TimeSplitters: Future Perfect — Xbox Decompilation

A matching decompilation of the original Xbox version of *TimeSplitters: Future Perfect* (2005): C and C++ source that compiles, with the original compiler, to the same machine code as the retail executable.

**It now builds and runs.** Together with your own copy of the game, the source links into a program that starts in the xemu emulator. Its menus, arcade matches, map maker and story levels load and can be played offline. It is a playable offline reconstruction undergoing compatibility testing, not a finished release: see [what has been shown](#does-it-run).

New to decompilation? The game was shipped as machine code only. This project writes source code again that produces the same machine code, function by function, so that the game can be read, studied and preserved.

This repository contains source code, tools and documentation. It contains no game executable, no assets and no Microsoft development files. You need your own copy of the game to check anything against it. Please read the [legal notes](docs/LEGAL.md).

## Progress

<!-- progress:start (written by tools/progress.py) -->
Accepted state of 2027-01-01. Percentages are rounded to one decimal place.

| Matching | Progress | Share | Count |
|---|---|---:|---:|
| Game functions | `█████████████████████████████░` | 98.6% | 10,281 of 10,428 |
| Game code bytes | `███████████████████████████░░░` | 91.1% | 3,162,346 of 3,472,036 |

| State of the game's own code | Functions | Share | Code bytes | Share |
|---|---:|---:|---:|---:|
| **Matching**: identical bytes, every address verified | 10,281 | 98.6% | 3,162,346 | 91.1% |
| **Tested, not matching**: passed the recorded differential tests | 6 | 0.1% | 10,456 | 0.3% |
| **Written, not verified**: source exists, behaviour not established | 141 | 1.4% | 299,234 | 8.6% |
| **Not written** | 0 | 0% | 0 | 0% |
| Total | 10,428 | 100% | 3,472,036 | 100% |

| FESL network library, counted separately | Progress | Share | Count |
|---|---|---:|---:|
| FESL functions | `█████████████████████████████░` | 98.3% | 1,081 of 1,100 |
| FESL code bytes | `███████████████████████████░░░` | 91.3% | 109,683 of 120,136 |

| State of the FESL network library | Functions | Share | Code bytes | Share |
|---|---:|---:|---:|---:|
| **Matching** | 1,081 | 98.3% | 109,683 | 91.3% |
| **Written, not matching** | 19 | 1.7% | 10,453 | 8.7% |
| Total | 1,100 | 100% | 120,136 | 100% |
<!-- progress:end -->

### Three different questions

| Question | Game | FESL network library | Where |
|---|---|---|---|
| **Reconstruction:** is there source for it? | all 10,428 functions | all 1,100 functions | `src/` |
| **Byte matching:** does the source compile to exactly the original's bytes, and does it count officially? | 10,281 of 10,428 | 1,081 of 1,100 | the tables above |
| **Runtime:** what has the built program been seen to do? | see [Does it run?](#does-it-run) | System Link matches between two emulated consoles | [Build readiness](docs/BUILD_READINESS.md) |

None of these answers another one. Source can exist and be wrong, a match says nothing about data or about the program as a whole, and a successful test proves neither a match nor equal behaviour everywhere.

The 19 remaining FESL functions compile to different bytes. Two earlier matches now count after independent review. Their source is marked `FORM UNCERTAIN`. [What was tried and why they count](docs/VERIFICATION.md#attempt-limits).

The states in the tables are never added together. Only the first one means that a function is finished. [How progress is counted](docs/VERIFICATION.md#how-progress-is-counted) has the exact rules.

The main figures cover the game's own code, including the online code that calls FESL. FESL 1.4 itself, EA's network library, is counted separately and never added to them. System Link needs it, and so would online play.

The executable also contains 1,165 identified functions of the Xbox SDK and C runtime (219,615 bytes). These are not being decompiled. Another 31,619 bytes in the game's code range belong to no known function. Most of them are jump tables.

**Every known function of the game has source.** That does not mean finished: 147 functions do not match, and for 141 of them it is not established that they behave like the original.

The [changelog](CHANGELOG.md) shows how the figures changed, and separates new matches from corrections of the list of functions.

## Does it run?

Yes, in an emulator and offline. This is a separate question from the matching figures above. [Build readiness](docs/BUILD_READINESS.md) has every test with its limits.

| Shown so far | Not shown |
|---|---|
| all 15 arcade levels and all 13 modes played briefly | a story level from beginning to end, or the campaign |
| a full 10-minute match with two players on one screen and six bots, with results | bosses, vehicles, all films |
| all 13 story levels loaded and played briefly, 11 of them continued from a checkpoint | sound compared with the original by ear |
| profiles and custom maps exchanged with the retail game, both ways | real Xbox hardware |
| the map maker | online play, whose servers no longer exist |
| **System Link against the retail game**, in both directions: a match from discovery to the same results on both consoles. This needs a separate, experimental build with the reconstructed network library | System Link without drops: [our build once fell out of a match](docs/BUILD_READINESS.md#system-link), cause unknown. System Link with more than two consoles, with a player who leaves, with losses on the line, or on real hardware |
| | voice chat, with any build |

Most of these tests were done by scripts, with the retail game beside the rebuilt one. A person tried the controls and found that they seemed right. The tests are spread over three successive builds. The arcade levels and modes were run on the first of them, and four story levels only on the second. All of these offline tests belong to earlier states of the source than this one. The System Link matches were played with two other programs, one from the ninth update and one from an earlier state of this one. [Build readiness](docs/BUILD_READINESS.md#which-program-was-run) tells the programs apart.

Tests like these find faults. They do not prove that the program behaves like the original everywhere, and a few differences [are known](docs/KNOWN_DEVIATIONS.md).

## What "matching" means

A function matches when the compiler's output for our source equals the original function byte for byte, after every call target and data address has been resolved and checked against the original. A match is strong evidence that the source is equivalent to what the developers compiled. It says nothing about names or comments: the retail executable has no symbols, so nearly all names here are ours, and some are guesses. Where several ways of writing something give the same bytes, the comment says `FORM UNCERTAIN` and [names what is a guess](docs/STANDARDS.md#forms-that-leave-no-instruction).

## Target

| | |
|---|---|
| Game | TimeSplitters: Future Perfect, original Xbox, retail |
| Title ID | `0x45410066` (North American region flag, version 1) |
| Executable | `default.xbe`, 6,270,976 bytes, built 28 February 2005 |
| SHA-256 | `3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc` |
| Compiler | Visual C++ 7.1 (13.10.3077) from the Xbox SDK |
| SDK | 5849.15, see [Setting up](docs/SETUP.md#which-sdk) |

Other regions and versions have not been examined.

## How this was made

Most of this work was done by AI agents, directed by the maintainer. They wrote the reconstructed source, including its names and comments, as well as the tools and the documentation. The review that each accepted state goes through was also done by an AI agent, separate from the ones that wrote the code. It was not a line-by-line review by a person. The tests of the running game were mostly automated as well.

Contributions by other people keep their authors in the history, and the [changelog](CHANGELOG.md) names them. So far they are by [JizzyRivers](https://github.com/JizzyRivers).

The matches do not depend on trusting any of that: they are byte comparisons with the original executable, and anyone with the game and the compiler can repeat them. Names, comments and functions that do not match have no such proof, so read them critically and [report mistakes](CONTRIBUTING.md#reporting-a-mistake). Contributors are free to work with or without AI tools.

## Goals

1. Source for every function of the game, and of the FESL library in it, that compiles to the original's bytes.
2. Source that people can read and maintain. A match does not justify code that nobody would write.
3. An honest record of what is proven, what is tested and what is only believed.
4. A complete program that can be run and studied, and that behaves like the original.

See the [roadmap](docs/ROADMAP.md).

## What works today

- All source files compile with the original compiler and one common set of flags.
- `tools/check.py` compares every function with the original and verifies every address and constant it refers to.
- `tools/difftest.py` runs our version and the original's side by side in a CPU emulator, for functions that do not match.
- `tools/verify.py` checks that no accepted match has been lost.
- `tools/link.py` links everything into one program, for local use. [How to build it](docs/SETUP.md#building-a-program).
- `tools/linkaudit.py` compares the linked program with the retail executable and finds faults that a comparison of single functions cannot see. [What it checks](docs/VERIFICATION.md#auditing-the-linked-program).

## What does not

- The unfinished functions are mostly the larger ones, which is why the share of bytes is lower than the share of functions. [docs/UNFINISHED.md](docs/UNFINISHED.md) lists every one.
- There is no online play. The normal build does not use the reconstructed FESL library yet: a small stand-in that always answers "offline" takes its place there. It is not a reconstruction and is not part of any figure. The library is linked only by an [experimental build](docs/SETUP.md#with-the-reconstructed-network-library), whose audit is incomplete.
- Voice chat has never been tried. Until the sixth update its two modes were exchanged, see the [changelog](CHANGELOG.md).
- Most of the game's global data is declared but not defined in the source. The build takes it from your own executable.
- Many structure fields are unknown and are named after their offset (`unk4C`). Many functions are still called `sub_` and their address.
- A few functions are [known to behave slightly differently](docs/KNOWN_DEVIATIONS.md) from the original.

The remaining functions are hard for one main reason: this compiler's choice of registers, stack slots and instruction order depends on details of the source that leave no other trace. A function can be logically complete and still differ in two instructions.

## Getting started

You need Windows, Python 3.12, your own `default.xbe` and your own copy of Xbox SDK 5849.15. [docs/SETUP.md](docs/SETUP.md) has the details, also on other versions. Then:

```
python tools/check.py src/a/playsound.c   compare one file with the original
python tools/verify.py                    check everything
```

Without the game or the SDK you can still read the source, improve names and documentation, and run `python tools/verify.py --quick`.

## Contributing

Contributions are welcome, from a single better name to a large function. Start with [CONTRIBUTING.md](CONTRIBUTING.md).

| Document | Contents |
|---|---|
| [CONTRIBUTING.md](CONTRIBUTING.md) | choosing work, claiming it, submitting it, reporting mistakes |
| [LICENSE.md](LICENSE.md) | what is licensed under MIT, and what is not |
| [docs/SETUP.md](docs/SETUP.md) | prerequisites and configuration |
| [docs/STRUCTURE.md](docs/STRUCTURE.md) | what is where |
| [docs/STANDARDS.md](docs/STANDARDS.md) | which source is accepted, and which is not even if it matches |
| [docs/MATCHING_GUIDE.md](docs/MATCHING_GUIDE.md) | how to get a match: a method and known compiler patterns |
| [docs/VERIFICATION.md](docs/VERIFICATION.md) | the tools, what they prove, how progress is counted |
| [docs/BUILD_READINESS.md](docs/BUILD_READINESS.md) | how the program was run and tested, and what is still open |
| [docs/SYSTEMS.md](docs/SYSTEMS.md) | what is known about the game's main objects |
| [docs/QUIRKS.md](docs/QUIRKS.md) | oddities of the original that are kept on purpose |
| [docs/KNOWN_DEVIATIONS.md](docs/KNOWN_DEVIATIONS.md) | where our source is known to differ in behaviour |
| [docs/UNFINISHED.md](docs/UNFINISHED.md) | every function that is still open |
| [docs/REFERENCES.md](docs/REFERENCES.md) | sources, related projects, how to cite outside work |
| [CHANGELOG.md](CHANGELOG.md) | what changed between the published states |

## Sources and related projects

The reconstruction is made from two primary sources: the retail Xbox executable and the original compiler. Every match is checked against that executable. Outside research has contributed no function bodies. The machine code of a published PS2 demo of *Future Perfect* helped with ten matches of the fourteenth update, and [two development builds of *Second Sight*](docs/REFERENCES.md#other-builds-and-other-games) with four matches in all. Where the demo shows something that the Xbox version does not, the comment in the source says so. Names came from other projects: `PakEntry.packedSize`, and the words for about 40 fields and 5 types from the debugging information of a published *TimeSplitters 2* demo. That demo also suggested the three points and two arrays in a helper in `0xC38F0`, how to draw the edges of a trail in `0x13A50`, and arrays in `0x1028E0`. Each name was checked against our own executable, and some remain marked as guesses. Projects that study the compiler or use the same one, among them [c2scope](https://github.com/NoahBPeterson/c2scope) and [halo2-decompiled](https://github.com/kirklandsig/halo2-decompiled), were read for ideas, which were then tested here. Some held, others did not.

These are independent projects, most of them about the same series. They were catalogued after the first public release, and being listed does not by itself mean that they contributed.

| Project | Subject |
|---|---|
| [timesplitters-fp-ps2-decomp](https://github.com/ManoloEightBits/timesplitters-fp-ps2-decomp) | *Future Perfect*, PS2: matching decompilation. Consulted for `packedSize` |
| [timesplitters-future-perfect-pc](https://github.com/TheDoffman/timesplitters-future-perfect-pc) | *Future Perfect*, Xbox: static recompilation for PC. Consulted, nothing taken |
| [TimeSplittersDecomp](https://github.com/MoAttic/TimeSplittersDecomp) | *TimeSplitters* 1, PS2: matching decompilation. Consulted, nothing taken |
| [RyanJGray/OpenRadical](https://github.com/RyanJGray/OpenRadical), continued as [OpenMonkey](https://codeberg.org/OpenMonkey/ts-ps2-decomp) | *TimeSplitters 2*, PS2 demo: debugging information. The source of most of these names |
| [OpenRadical](https://github.com/OpenRadical) | community tools. Its `tspak` was consulted for `packedSize` |
| [perfect_dark](https://github.com/n64decomp/perfect_dark) | *Perfect Dark*, Nintendo 64: historical context only, no shared code assumed |

[docs/REFERENCES.md](docs/REFERENCES.md) has the full list, the origin and reliability of outside information, and how to cite it.

## Legal

This is an independent, unofficial research and preservation project. It is not affiliated with, endorsed by or supported by the rights holders of the game, by Microsoft or by anyone else connected with the original. All trademarks belong to their owners.

The project's own work, which means its tools, tests, documentation and original contributions, is available under the MIT License, as far as its authors have rights to license. **The license does not cover the game, the reconstructed game code or the reconstructed FESL library.** No license to the underlying third-party material is granted by this project. [LICENSE.md](LICENSE.md) has the exact scope, and [docs/LEGAL.md](docs/LEGAL.md) explains it.
