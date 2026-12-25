# References

What this project rests on, which outside work was consulted, and which other projects are related to it. Reviewed on 2026-12-25. Projects change, so check their own pages for their present state.

Being listed here does **not** mean that a project contributed to this one. Contributions are listed under [What outside work has contributed](#what-outside-work-has-contributed), with the evidence.

## Summary

| Category | What | Contributed to the reconstruction? |
|---|---|---|
| [Primary technical references](#primary-technical-references) | the retail executable and the original SDK with its compiler | yes, everything rests on them |
| [Development and verification tools](#development-and-verification-tools) | capstone, unicorn, clang, Python, IDA Pro | as tools |
| [Outside research consulted](#outside-research-consulted) | documents of three projects, read for specific questions | one field name |
| [Related projects](#related-projects) | other work on the series | no, unless named above |
| [Historical and architectural references](#historical-and-architectural-references) | earlier games and the studio's history | no |
| [Community research and documentation](#community-research-and-documentation) | archive tools, symbol maps, file formats, online services | one of them, for the same field name |

**When they were found.** The first public release of this repository was made on 2026-12-24. The project's records from before it name no outside decompilation, recompilation or community project. All the projects below were catalogued afterwards, beginning on the evening of the same day.

## Primary technical references

| Reference | Used for | Reliability |
|---|---|---|
| The untouched retail `default.xbe` of the North American Xbox release ([hash](SETUP.md#the-executable)) | every comparison, address, constant and text | the authority. If anything disagrees with it, it is right |
| Xbox SDK 5849 with Visual C++ 7.1 (13.10.3077) | compiling, and identifying SDK functions in the executable by their bytes | the original compiler, as shown by the exact matches |

Neither is distributed here, see [LEGAL.md](LEGAL.md).

## Development and verification tools

| Tool | Used for |
|---|---|
| [Capstone](https://www.capstone-engine.org/) | disassembling the original and our code |
| [Unicorn](https://www.unicorn-engine.org/) | running both versions side by side in differential tests |
| [Clang](https://clang.llvm.org/) | reading declarations for the static checks. It never decides a match |
| [Python](https://www.python.org/) | all tools in `tools/` |
| IDA Pro 9.1 | the first list of functions and listings for reading. Its output is not in this repository, and functions it missed were added by hand |

## Outside research consulted

These documents were read to answer specific questions about our source.

| Source | State read | Question | Result |
|---|---|---|---|
| [ManoloEightBits/timesplitters-fp-ps2-decomp](https://github.com/ManoloEightBits/timesplitters-fp-ps2-decomp), `docs/BINARY.md` | `cf837b0` | the fourth word of an entry in a `P5CK` archive | **used**, see below |
| [OpenRadical/tspak](https://github.com/OpenRadical/tspak) | not recorded | the same | **used**, see below |
| [TheDoffman/timesplitters-future-perfect-pc](https://github.com/TheDoffman/timesplitters-future-perfect-pc), analysis documents | `4758ad1` | a field that describes how strongly a prop is pulled, and two fields of a bot's settings | nothing taken. The first agreed with a name we already had. For the others no name was changed |

### What outside work has contributed

| Our name | Outside term | Source | Our own evidence |
|---|---|---|---|
| `PakEntry.packedSize`, offset 0x0C, `include/pak.h` (was `unk0C`) | packed length | the PS2 project and tspak, as above | `pakFileRead` (0x62D20): when the field is not 0, it reads that many bytes, places them at the end of the target and passes both on to 0x35DE70 |

That is the complete list so far. No code was copied or translated from any project, and no outside match, test or percentage is counted here.

## Related projects

Independent projects. None of them is part of this one, and this one does not speak for them. Descriptions follow their own pages.

### Future Perfect

| Project | What it is | Relevance here | Limits |
|---|---|---|---|
| [ManoloEightBits/timesplitters-fp-ps2-decomp](https://github.com/ManoloEightBits/timesplitters-fp-ps2-decomp) | matching decompilation of the North American PS2 release | the closest counterpart: same game, documented records, tables and formats | another compiler and other graphics hardware. Some names are inferred from *TimeSplitters 2* |
| [caz-iii/tsfp-decomp](https://github.com/caz-iii/tsfp-decomp) | matching decompilation of the North American GameCube release, part of OpenMonkey | the same game on a third platform | origin of its names not established by us |
| [TheDoffman/timesplitters-future-perfect-pc](https://github.com/TheDoffman/timesplitters-future-perfect-pc) | experimental PC port by static recompilation of the North American Xbox release | describes observed behaviour of the Xbox version | translates machine code. It does not recover the original source |
| [lmplied/TSFPRecomp](https://github.com/lmplied/TSFPRecomp), [NeilSeligmann/tsfp-recomp](https://github.com/NeilSeligmann/tsfp-recomp) | static recompilations of the North American Xbox release | the second names the same executable hash as this project | as above |
| [ValdiaKun/TimeSplitters](https://github.com/ValdiaKun/TimeSplitters) | reimplementation for PS Vita, based on the European PS2 demo | archives and character models | early state, PS2 data |

### Earlier games of the series

| Project | What it is | Relevance here | Limits |
|---|---|---|---|
| [MoAttic/TimeSplittersDecomp](https://github.com/MoAttic/TimeSplittersDecomp) | matching decompilation of *TimeSplitters* (PS2, 2000) | how the systems of the first game were divided and named | five years older, another compiler |
| [RyanJGray/OpenRadical](https://github.com/RyanJGray/OpenRadical) | source trees generated from debugging information, above all that of a *TimeSplitters 2* demo of October 2001 | original names of functions, types and files, for that demo | no license stated. See the note below |
| [OpenMonkey/ts-ps2-decomp](https://codeberg.org/OpenMonkey/ts-ps2-decomp) | the continuation of the project above, for *TimeSplitters* 1 and 2 | the same | the same source, not a second witness. No license stated. See the note below |
| [phobos665/split2-recomp](https://github.com/phobos665/split2-recomp) | static recompilation of *TimeSplitters 2* for the Xbox | the preceding game on the same console, with notes on file formats | another game, other sizes |
| [Crystal Cut](https://github.com/Destinity13/TimeSplitters-2-Native-Recomp-Windows-Linux-SteamDeck) | PC port of *TimeSplitters 2* by static recompilation of the PS2 version | context only | PS2 hardware |

**Note.** The trees of OpenRadical and OpenMonkey also contain a part for *TimeSplitters 4*, which was never released. That part is not used here in any way, and neither is anything else that comes from leaked or unreleased material.

### The same method elsewhere

The PS2 project also names [Open-Ape/ae3-decomp](https://github.com/Open-Ape/ae3-decomp) (*Ape Escape 3*) and [whirl-tour-ps2-decomp](https://github.com/ManoloEightBits/whirl-tour-ps2-decomp), which share its compiler or tools, and the compiler collection [decompme/compilers](https://github.com/decompme/compilers). They have no technical connection to this project.

## Historical and architectural references

| Reference | Relevance | Limits |
|---|---|---|
| [n64decomp/perfect_dark](https://github.com/n64decomp/perfect_dark), a complete matching decompilation of *Perfect Dark* (Nintendo 64), mirrored from [ryandwyer/perfect-dark](https://gitlab.com/ryandwyer/perfect-dark) | founders of Free Radical Design came from Rare, the developer of that game. Some vocabulary is similar | **no shared code is assumed.** A similar word is no evidence about ours |
| [Time to Split: the life and death of the Free Radicals](https://www.gamedeveloper.com/design/time-to-split-the-life-and-death-of-the-free-radicals), Game Developer, 2016 | history of the studio. It describes the first engine as written by the studio itself | journalism, not a technical source |

The *TimeSplitters* 1 and 2 projects above belong here too: they show an earlier state of the series. Functions were split, merged and renamed between the games.

## Community research and documentation

| Source | Contents | Reliability |
|---|---|---|
| [OpenRadical](https://github.com/OpenRadical), an organisation separate from the repository of the same name | `tspak` (extracts the archives of all three games), Noesis plugins, `symbol_maps` | the archive layout can be checked. The only symbol map is for *TimeSplitters 2* on the GameCube, and the origin of its names is not stated |
| [tastymorsel/tsfp_unpak](https://github.com/tastymorsel/tsfp_unpak) | extracts Future Perfect's archives | can be checked |
| [GoomiiV2/TS-ReSplit](https://github.com/GoomiiV2/TS-ReSplit) | readers for archives, models and levels, mostly of *TimeSplitters 2* | reconstructed by observation |
| [dead-game-entrepreneurs/rei-nation](https://github.com/dead-game-entrepreneurs/rei-nation) | a server for EA's former online services, with the PS2 version of this game among its titles | may help when work on [FESL](ROADMAP.md#4-decompile-fesl) starts. Describes the network protocol, not our library |

## How reliable is a piece of information?

From strongest to weakest:

| Kind | Example | What it can support here |
|---|---|---|
| bytes of the retail executable | an instruction that reads a field | a claim about the original |
| a fact anyone can check in a retail binary | the layout of an archive | a claim, after checking it in ours |
| an original name from another game or platform | a debugging symbol of a 2001 demo | a hint about what the developers called something then |
| a name given by a person or a tool | a label in a symbol map | a hint |
| a reading of decompiled code, or a guess | a field description in another project | a question to ask of our own bytes |

Two projects that share a source count as one. An Xbox name that appears elsewhere after 2026-12-24 may have come from this repository.

## Citing outside work

For contributors:

1. **Look for evidence in our executable first.** An outside name goes in only if our own bytes support it: the same text, constant, table, callers or use of the field. Otherwise keep `unkXX` or mark it as a guess.
2. **Say where it came from.** In the pull request, give the project, the file or page, the commit or date, what you took from it, and your evidence with addresses. This also applies to names and ideas, not only to text.
3. **Add a row** to [What outside work has contributed](#what-outside-work-has-contributed) for each name you took. If you consulted something and took nothing, a line under [Outside research consulted](#outside-research-consulted) is welcome.
4. **Do not copy or translate code**, whatever the license. Code for another compiler says little about ours, several projects have no license, and others have terms this repository does not meet.
5. **Nothing leaked or unreleased.** No leaked source, SDK, internal document or prototype, and nothing derived from one.
6. **Nothing outside replaces verification.** A match comes from `tools/check.py`, a tested function from `tools/difftest.py`. [STANDARDS.md](STANDARDS.md) applies unchanged.

If you work on one of these projects and find it described wrongly, or credit missing, please open an issue.
