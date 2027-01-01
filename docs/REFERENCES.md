# References

What this project rests on, which outside work was consulted, and which other projects are related to it. Reviewed on 2026-12-28. Projects change, so check their own pages for their present state.

Being listed here does **not** mean that a project contributed to this one. Contributions are listed under [What outside work has contributed](#what-outside-work-has-contributed), with the evidence.

## Summary

| Category | What | Contributed to the reconstruction? |
|---|---|---|
| [Primary technical references](#primary-technical-references) | the retail executable and the original SDK with its compiler | yes, everything rests on them |
| [Development and verification tools](#development-and-verification-tools) | capstone, unicorn, clang, Python, IDA Pro | as tools |
| [Outside research consulted](#outside-research-consulted) | records of several projects, read for specific questions | names of fields and types, ideas about the compiler, clues to matches and open functions, part of the declaration of one helper, no function bodies |
| [Related projects](#related-projects) | other work on the series | no, unless named under [What outside work has contributed](#what-outside-work-has-contributed) |
| [Historical and architectural references](#historical-and-architectural-references) | earlier games and the studio's history | no |
| [Community research and documentation](#community-research-and-documentation) | archive tools, symbol maps, file formats, online services | one of them, for one field name |

**When they were found.** The first public release of this repository was made on 2026-12-24. The project's records from before it name no outside decompilation, recompilation or community project. All the projects below were catalogued afterwards, beginning on the evening of the same day.

## Primary technical references

| Reference | Used for | Reliability |
|---|---|---|
| The untouched retail `default.xbe` of the North American Xbox release ([hash](SETUP.md#the-executable)) | every comparison, address, constant and text | the authority. If anything disagrees with it, it is right |
| Xbox SDK 5849.15 with Visual C++ 7.1 (13.10.3077). Until the fifth update: 5849.1 | compiling, linking, and identifying SDK functions in the executable by their bytes | the original compiler, as shown by the exact matches. The linker's record in the retail header says the same: all 667 C and 265 C++ objects, libraries included, were made by build 3077 |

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

These records were read to answer specific questions about our source.

| Source | State read | Question | Result |
|---|---|---|---|
| [ManoloEightBits/timesplitters-fp-ps2-decomp](https://github.com/ManoloEightBits/timesplitters-fp-ps2-decomp), `docs/BINARY.md` | `cf837b0` | the fourth word of an entry in a `P5CK` archive | **used**, see below |
| ManoloEightBits/timesplitters-fp-ps2-decomp again, five documents, and names and declarations of the network library's classes in `src/fesl` and `src/game/online` | `1a3b39a` | whether the objects that listen to FESL are classes, and what their functions are for | nothing knowingly taken. It agrees with what our executable shows: the library calls them with the object in `ecx`. For the names of the library's classes see [below](#names-of-the-fesl-library). Its function bodies were not read, and neither was the part of `docs/BINARY.md` about other builds of the engine |
| [OpenRadical/tspak](https://github.com/OpenRadical/tspak) | not recorded | the fourth word of an entry in a `P5CK` archive | **used**, see below |
| [TheDoffman/timesplitters-future-perfect-pc](https://github.com/TheDoffman/timesplitters-future-perfect-pc), analysis documents | `4758ad1` | a field that describes how strongly a prop is pulled, and two fields of a bot's settings | nothing taken. The first agreed with a name we already had. For the others no name was changed |
| [RyanJGray/OpenRadical](https://github.com/RyanJGray/OpenRadical), [`types.log`](https://github.com/RyanJGray/OpenRadical/blob/daa8c25/ts2/opm53/generated/types.log) and symbol list: debugging information of the *TimeSplitters 2* demo on an *Official PlayStation Magazine* disc of 2001 | `daa8c25` | what fields and records of levels, props, characters, players, views and model parts are called | **used**, see below. The offsets differ from ours everywhere, so the field names do not imply a shared layout. The helper and trail below also draw on local declarations. Several proposals were refuted by our bytes and dropped. The decompiled code in the same repository was not used |
| [phobos665/split2-recomp](https://github.com/phobos665/split2-recomp), [`xbr.md`](https://github.com/phobos665/split2-recomp/blob/e527805/docs/formats/xbr.md) and other format documents | `e527805` | the parts and bones of a model | a second witness for `Bones`, see below |
| [MoAttic/TimeSplittersDecomp](https://github.com/MoAttic/TimeSplittersDecomp), [symbol list](https://github.com/MoAttic/TimeSplittersDecomp/blob/d6a5f9e/versions/us-2.0/symbols.tsv) of the retail game | `d6a5f9e` | what the lists of a level are called | no name taken. It also has the words patrol route |
| [OpenRadical/symbol_maps](https://github.com/OpenRadical/symbol_maps) | `3e8da41` | original names of functions | nothing usable: mostly placeholders |

### Compiler research

Two projects study the compiler itself. Their documents were read, their tools and code were not used. Agreement between the two may be one witness, not two, because it is not known how far they share their sources.

| Source | State read | What it is | Limits |
|---|---|---|---|
| [NoahBPeterson/c2scope](https://github.com/NoahBPeterson/c2scope) | `c53f4cdc` | a study of the code generator of Visual C++. Its copy of 13.10.3077 has the same SHA-256 as the one used here | about 20 documents read, most in part. Many statements are about later versions or x87 code |
| [kirklandsig/halo2-decompiled](https://github.com/kirklandsig/halo2-decompiled) | `253afec` | decompilation of *Halo 2* (Xbox). It names the same compiler version, without a hash | compiler documents only. The game is built with whole-program optimisation, which ours is not |

An outside statement about the compiler is a question to us, never a rule. This is what became of them:

| Class | Examples |
|---|---|
| **Known here before, found by them independently** | the order of operands, stack places and saved registers follows running numbers and weights; the formula for inlining |
| **Reproduced by our own tests** | instructions that read memory are placed first in whole-number code; a constant that is also stored as a byte is kept in `ebx`; `0 < n` in front of a loop; a stretch of instructions is ordered in pieces of 81 steps. See the [figures](MATCHING_GUIDE.md#measured-behaviour) |
| **Held in part** | which locals share a stack place: the newest free one is preferred, but whole frames could not be predicted |
| **Hypothesis, not confirmed here** | the exact rank of a product of two fields; most of the other statements, which were read but not tested |
| **Contradicted by our experiments** | that `0` and `0.0f` are one constant; that of two equally weighted values the one set in the later block gets its register first; that the cycle counts for x87 also explain SSE code; that a value read from memory always becomes the second operand of an SSE instruction; that the numbers of an inline function's parameters are given to the variables that follow. Some of these were stated for x87 code or for other versions, so this may be a difference of the flags or the version |
| **Withdrawn** | our reading that only plain loads are placed first. It was too narrow |

No match rests on these documents. *Halo 2* is used for compiler behaviour only: the project itself says that some of its names once came from unreleased builds, so none of its names, comments or file divisions are used here.

Both projects were read again on 2026-12-25: c2scope up to `2817145`, and pull requests, issues and four documents of halo2-decompiled. The questions were about the cases still open here, above all the order in which values are read back from the stack. No statement was adopted. Both also report that unused declarations can change the order of two reads, which agrees with [three functions here](MATCHING_GUIDE.md#measured-behaviour). The cause is not established.

On 2026-12-26 the published documents and histories of these and further projects with the same or a similar compiler were read: [Voodoo-Vince-Decomp](https://github.com/Gmooof2/Voodoo-Vince-Decomp), whose published hashes show that its compiler and linker files are the same as ours, [thunderclap](https://github.com/matthewfcarlson/thunderclap), [3s-decomp-ogxb](https://github.com/Manya3084/3s-decomp-ogxb), [scarface_decomp](https://github.com/NoahBPeterson/scarface_decomp) and [deltasquad](https://github.com/ianfrombailey/deltasquad). Some of these projects have also worked with material from unreleased builds. Their findings about the compiler were read as questions only, to be tested on our own executable. No code, no names and no files were taken, and by the project's records none of the findings it follows is known to rest on such material. One finding of thunderclap could be reproduced here: the number of unused declarations in front of a function can change its code.

### Names of the FESL library

Three class names of FESL stand in the retail executable: `HubSingle`, `ServiceHubImpl` and `TheaterService`. Others are formed after words that stand there, such as the names of source files and members (`mClubService`). The rest are our own and describe what the code does.

Sixteen names, among them `ServiceHubImpl` and `BlobServiceImpl`, are the same as in the public PS2 project. Its list of names had been read before this work began. The project's records do not show that any was taken from there, and do not rule it out for every one. Names of methods and fields were not compared.

`src/fesl/md5.c`, `sha1.c`, `rc4.c` and `rsa.c` are public algorithms, reconstructed from the executable. By the project's records no published implementation was open while they were written. General knowledge of the algorithms cannot be ruled out.

### Other builds and other games

Development builds, prototypes, published demos and other executables of related games may be consulted for comparison and history. Up to the ninth update this page excluded unreleased builds, and none had been used. The maintainer changed that on 2026-12-28.

- **They only suggest questions.** The retail executable of *Future Perfect* is the only target. A finding from another build counts for nothing until our executable supports it by itself.
- **What was used is listed here,** with the build and our own evidence.
- **Still excluded:** leaked source code, leaked SDKs and internal documents, and copying code that other projects have reconstructed.
- **Nothing of these builds is distributed here:** no executables, no extracted files, no development material.

**Consulted so far:** two builds of *Second Sight* (2004) for the Xbox, an earlier game of the same studio, and two PS2 demos from magazine discs, one of *Future Perfect* itself and one of *TimeSplitters 2*. The maintainer provided all four.

| Build | What it is | How that was checked |
|---|---|---|
| 14 June 2004 | preview code | its code puts together the text "Preview Code Jun 14 2004", at two places. The public prototype catalogue Hidden Palace lists a build with the same checksum |
| 14 July 2004 | review code | its code puts together the text "Review Code Jul 14 2004". The same catalogue lists a build with this name and build time, but gives no checksum |

These names are what the two builds of *Second Sight* call themselves. The headers of both are made for development consoles, so neither is the retail release. How each copy was distributed at the time is not established here.

| What it led to | What was seen there | Evidence in *Future Perfect* |
|---|---|---|
| the match of `0x97C00`, `src/c/objinst.c` | at the corresponding place both builds clear the same field of 8 bytes: June by calling `memset`, July with two stores in place. That suggested looking at a field which our source set to 0 as a single value | another function of the retail executable fills the same field in a loop that runs once (0xDB07F to 0xDB0B4), so it is a list with one place. With `memset` all 930 bytes are equal. A loop in its place was not tried and might give the same bytes |
| the match of `0x150960`, `src/e/quat.c` | in June, quaternion interpolation (`0xB5016`) calls `0x1216E` and `0x120E6` to square the components of a difference and a sum in place | the store at `0x150A2C` puts the square of z in the later word of `q[2]`. It leaves open whether there were separate helpers |
| the match of `0x744F0`, `src/b/menu.c` | the June function at `0x373FE` sets a minimum of one line after checking the text | the retail function loads `1.0` early at `0x744FB`. That leaves the position of the minimum in the source open |
| `texAnimMark` in `src/c/objinst.c` | June has a separate function at `0x48598` to mark the textures used by an animation | the name and forced inlining are guesses. The caller `0x8DD10` still differs |
| `padAxis` in `src/f/padState.c` | six calls to `0xC91DC` in June suggested one helper for sticks and triggers | the dead zone depends on the input. The names are guesses and `0x18FF70` still differs |
| an early ending in the match of `0xC54A0`, `src/c/chrmove.c` | for one kind of character, both builds restore two values and return at once (June `0x65F21`, July `0x8E82D`). The same steps stand again at the end of the function (June `0x66275`) | the retail function has these steps only once. From `0xC5742` on it uses other scratch registers than our earlier text did, which an ending of its own explains. That is indirect evidence. The function matches now. The last step came from the demo of *Future Perfect*, see below |
| local variables in `0xCCAB0`, `src/c/view.c` | in both builds (June `0x6EDC9`, July `0x99E90`) the vector cleared at the start is used only by cases 13 to 15 and 28, the camera's position in cases 2, 4 and 27 is another variable, and the two matrices at the end are separate from the third. In June the movement in case 2 is a vector of its own, not the quaternion of case 27 | the function came closer and still differs. That **each** case has its own position, and all of case 31, are our own guesses: neither build has that case |

Neither build of *Second Sight* supplied names.

#### The two PS2 demos

| Demo | Disc | Date |
|---|---|---|
| *TimeSplitters: Future Perfect* | demo disc 56 of the *Official PlayStation 2 Magazine* (UK and Australia), volume `SCED_53122` | the executable's file date on the disc is 24 November 2004, and the disc was made on 20 December 2004. The magazine's issue is that of February 2005, which says nothing about the age of the program. The header of the retail Xbox executable says 28 February 2005, about three months later. A file date does not prove the day of compiling |
| *TimeSplitters 2* | demo disc 53 of the *Official U.S. PlayStation Magazine*, volume `SCUS_97176` | file date 5 October 2001. This executable still has its debugging information |

**What the *Future Perfect* demo can show.** It is the same game at an earlier state, made by another compiler for another processor. Its machine code was read instruction by instruction, above all to see how a function was divided and which values had a variable of their own. It does not prove that the Xbox version was written the same way. Every match still rests on the retail executable, and the comments mark what is only inferred.

| Match | What was seen in the demo | What the Xbox executable shows |
|---|---|---|
| `0x1028E0`, `src/d/fx.c` | pointers to two members of the glass pane (`0x20CF60`, `0x20CF68`) | with the pointers, most of the differences went away at once. The arrays for corners and middle follow the debugging information of the *TimeSplitters 2* demo, and so, by the project's records, does the order of two assignments. The stack frame agrees with the arrays |
| `0x1FD950`, `src/g/scripts1F8.c` | the normal of a wall is worked out from two whole vectors (`0x343180` to `0x3431E0`) | some macros were found by trying. Two addresses support the loop over the axes (`0x1FDE40`, `0x1FDE9F`) |
| `0xC54A0`, `src/c/chrmove.c` | three differences between positions are stored as pairs of their own (`0x1C2338`, `0x1C23B8`, `0x1C2404`) | keeps none of the new pairs in memory, but without them it does not match |
| `0x1D7200`, `src/g/scripts1D5.c` | one vector serves as direction and as side of a strip (`0x31617C` to `0x3161B4`) | does not decide it: a separate variable gives the same bytes |
| `0xA3E40`, `src/c/prop.c` | two pairs, one of them used twice (`0x19B1E0` to `0x19B234`, `0x19B3BC`) | shows no array, but with four plain numbers it does not match |
| `0x1D1BD0`, `src/g/scripts1D5.c` | sine and cosine are worked out anew for each point (`0x30D66C`, `0x30D67C`), and one table is copied from the other (`0x30D684`) | two tables of 24 entries each lie in one piece. A conversion to double is needed |
| `0x7E800`, `src/b/menuitem.c` | the chosen width has a variable of its own (`0x15D1C8` to `0x15D204`) | without it 9 lines differ. How the choice was written is open |
| `0x363D90`, `src/h/lightBoard.c` | three separate stores of the last picture (`0x4D34CC`, `0x4D351C`, `0x4D3524`) | **one** store (`0x364494`). That the source still had three is inferred |
| `0x219CA0`, `src/i/scripts218.c` | a loop over a list with one entry (`0x360CCC` to `0x360D28`) | no loop. That it was still there is inferred |
| `0xD73B0`, `src/c/chr.c` | six branches, one for each part of a model (table at `0x6C368C`). For parts 1 to 5 the demo has no model either, so those branches could not run there | more than one branch is needed for the bytes, but two are enough. That all six were still there is inferred |

The same demo also helped to bring unfinished functions closer, for example `0x2007D0` and `0x17E010`, and to write others more plainly. Their comments say so. In `0x8A780`, `0xCCAB0` and `0x133AB0`, vectors are written as arrays because the *TimeSplitters 2* demo declares its local vectors that way. That is a lead from another game, not evidence.

No function or field was renamed after these demos in the fourteenth update.

### Contributions to this repository

| By | What |
|---|---|
| [JizzyRivers](https://github.com/JizzyRivers) | the matches of `0xFA3B0` ([#2](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/2)), `0x31E490` ([#3](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/3)) and `0xF89E0` ([#4](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/4)); the text that made `0x9DEB0` match ([#1](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1)); a [clue](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1#issuecomment-8085042603) that is part of the match of `0x71BE0`; the correction of the exchanged voice modes ([#5](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/5)); the linker option `/opt:icf` ([#6](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/6)); a public report that retail was linked with SDK 5849.15 ([#1](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1)) |

### What outside work has contributed

| Our name | Outside term | Source | Our own evidence |
|---|---|---|---|
| `PakEntry.packedSize`, offset 0x0C, `include/pak.h` (was `unk0C`) | packed length | the PS2 project and tspak, as above | `pakFileRead` (0x62D20): when the field is not 0, it reads that many bytes, places them at the end of the target and passes both on to 0x35DE70 |

**`0x245C0`, `src/a/copy.c` and `asmCopyBlocks` in `include/cpu.h`.** This function is hand-written assembly in the original. By its block sizes, limits and prefetch distance it has the form of the `memcpy` that AMD published for the Athlon. That was recognised from memory: no copy of AMD's source was compared. The instructions here are those of our executable, and the names of the labels are ours. One spelling comes from the published routine as remembered, not from the executable: the prefetch distance as `200 * 64 / 34 + 192`, where the executable only shows 568.

The words of the following names come from the debugging information of the *TimeSplitters 2* demo, through RyanJGray/OpenRadical as above. In the headers they are marked `TS2 demo (A)`, where A stands for an original name from a published build. They show what the developers called something in an earlier game. That our field is the same thing rests on our own executable only.

| Our name | Outside term | Our own evidence |
|---|---|---|
| `weather`, `numWeather` in `LevelSetup`, `weather` in `MapHeader` and `Editor` (`include/level.h`, `include/editor.h`) | `weatherdat`, `weatherdata_s` | 0x119960 reads the records in steps of 40 bytes. The table 0x5196DC loads rain for 1 and 2, snow for 3 |
| types `AlarmState` and `AlarmSetup` (`include/level.h`, `src/j/level25b.c`) | `alarmdata_s`, `setupalarm_s` | 0x25FA50 switches an alarm on, 0x2664D0 ends it |
| type `PropSpawnSetup` (`include/level.h`) | `setuppropspawn_s` | 0xA06C0, 0xA0640 and 0xA05C0 make a prop when something happens |
| types `PatrolRoute` and `RouteStep`, fields `patrolRoutes`, `numPatrolRoutes` and `ChrDef.patrolRoute`; guesses | `setupPatrolRoutes_s`, `patrolroutenum` | 0x26D6D0 picks the nearest step. A step has 12 bytes here and is one number there |
| `hitSensitivity`, `windSensitivity` (`include/effects.h`, 0x0C8 and 0x0CC) | the same | 0x1DDE30 and 0x1DDF10 multiply a hit and the wind by them |
| `Prop.closestLight`, 0x234 | `ClosestLight` | 0xA6880 and `src/c/proplight.c` |
| `Chr.hat`, 0xBC4; a guess | `hatprop`, `LIMB_HAT` | 0xC30A0, 0xC2E70 |
| `Chr.floorHeight`, `moveStopped`, `moveHitChr`, `lastChrHit`, from 0xBF8 | `FloorHeight`, `MoveHitObject`, `MoveHitChr`, `MoveLastChrHit` | 0xC53F0, 0xC4560 |
| `Chr.campPos`, `campTime`, `campTick`, from 0xA74; guesses | `campingpos`, `campingtimer` | 0x27C8C0 measures how long a character stays within 6 units of one place |
| `Chr.neckPos`, `neckHeight`, from 0xBB4 | `currneckpos` | 0xD19F0 |
| `Chr.progressPos`, 0xBA0 | `lastintervalpos`, `progress` | 0x27EFB0 |
| `Player.height`, `crouchHeight`, `eyeDist`, `eyeHeight`, `wantedEyeHeight`, `eyeOffset`, `eyeOffsetSteps`, from 0x080; the second and the last are guesses | `height`, `crouchheight`, `eyedist`, `eyeheight`, `desteyeheight`, `eyeheightoffset`, `eyeheightoffsetsteps` | 0xD2FD0, 0xD5EB0 |
| `PlayerView.halfHeight`, `halfWidth`, `fov`, `wantedFov`, `zoomFov`, from 0x37C | `cam1mfrustrumhalfheight`, `cam1mfrustrumhalfwidth`, `fovy`, `destfovy`, `zoomfovy` | 0xC77C0, 0x25E650 |
| `PlayerView.recoilMove`, `recoilMoveKeep`, `recoilTurn`, `recoilTurnKeep`, from 0x3A4; "recoil" is a guess | `recoilTranslateAmount`, `recoilRotateAmount` and the dampening of each | 0xC79C0 |
| `Bones.neck`, `head` (`include/model.h`) | `skelmtx_s`; also `xbr.md` of split2-recomp | 0x8FB20, 0xC30A0 |
| `RoomMesh.type`, `parent`, `numLights`, `lights` (`include/rooms.h`) | `type`, `parent`, `numlights` in `partdef_s` | 0x8FB20, 0x8F5E0, 0x9EF60 |

A few neighbouring names are our own words for something the demo also has, such as `Prop.useDistanceSq` and `useCosine` (its `activationdistsq` and `activationdot`).

**The trail in `0x13A50`, `src/a/fxdraw.c`.** The [demo declarations](https://github.com/RyanJGray/OpenRadical/blob/daa8c25/ts2/opm53/game/fx/particle.c) for `particleStraightTrailGfx` list `pos1[3]` and `pos2[3]`. There is no `putPair` in that file. That suggested writing both edges directly in our function. Removing our helper alone left 56 lines of assembly different. Multiplying age by `1.0f / life` as well gave a match. Division gives the same instructions there. The order of operands in later sums favours the product.

**The helper function `floorHeight` in `0xC38F0`, `src/c/chrmove.c`,** has three sources:

| What | From |
|---|---|
| a helper works out the height; it gets `x` and `z` by value; both edges are set in one loop over the axes | **our own work,** from the retail executable alone (0xC3AA1, 0xC3AAD), on 2026-12-24, before any outside project was read. The function did not match yet |
| three points as parameters, their names `p1`, `p2`, `p3`, and the arrays `d1[3]` and `d2[3]` | **the debugging information of the same demo,** where the function is called `calcfloorheight` |
| the brackets around `(0.0f - radius)` in `wallContains`, those in `DOT` and the order of the factors in the normal | found by trying [reduced copies](VERIFICATION.md#attempt-limits). The instructions at `0xC3A4C` and in the last sum show the operand order. The parentheses and even the use of a macro are guesses |

- **How the second row was checked:** the source tree of OpenRadical, generated from the debugging information, declares the function with exactly these parameters and arrays and has no bodies there. A second list in the same project was made by a decompiler, and its variables such as `fVar4` are made up. None of those is used here. At that time the project did not have the demo's executable. It has it since the fourteenth update, see [above](#the-two-ps2-demos).
- The names `d1` and `d2` have no effect on the bytes. That our original had three points is **not** shown.
- The decompiled bodies in that second list were not read, by the project's records. The formula comes from our executable.

The list of symbols of *TimeSplitters* 1 in [MoAttic/TimeSplittersDecomp](https://github.com/MoAttic/TimeSplittersDecomp) was read on 2026-12-28 as well. No name or match comes from it so far.

That is the complete list so far. No function body was copied or translated from any project. No match and no test comes from another project. Comparison with [Second Sight](#other-builds-and-other-games) helped with four matches, the [demo of *Future Perfect*](#the-two-ps2-demos) with ten, and the declarations of the *TimeSplitters 2* demo with the trail, the floor height and `0x1028E0`. Ideas about the compiler were tested here before they were used, see [above](#compiler-research). No outside match, test or percentage is counted here.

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
| [RyanJGray/OpenRadical](https://github.com/RyanJGray/OpenRadical) | source trees generated from debugging information, above all that of a *TimeSplitters 2* demo of October 2001 | original names of functions, types and files, for that demo. **Used** for the names, helper declaration and trail structure above | no license stated. See the note below |
| [OpenMonkey/ts-ps2-decomp](https://codeberg.org/OpenMonkey/ts-ps2-decomp) | the continuation of the project above, for *TimeSplitters* 1 and 2 | the same | the same source, not a second witness. No license stated. See the note below |
| [phobos665/split2-recomp](https://github.com/phobos665/split2-recomp) | static recompilation of *TimeSplitters 2* for the Xbox | the preceding game on the same console, with notes on file formats. Consulted for the bones of a model | another game, other sizes |
| [Crystal Cut](https://github.com/Destinity13/TimeSplitters-2-Native-Recomp-Windows-Linux-SteamDeck) | PC port of *TimeSplitters 2* by static recompilation of the PS2 version | context only | PS2 hardware |

**Note.** The trees of OpenRadical and OpenMonkey also contain a part for *TimeSplitters 4*, which was never released. That part is not used here. For what may be consulted and what may not, see [above](#other-builds-and-other-games).

### The same method elsewhere

The PS2 project also names [Open-Ape/ae3-decomp](https://github.com/Open-Ape/ae3-decomp) (*Ape Escape 3*) and [whirl-tour-ps2-decomp](https://github.com/ManoloEightBits/whirl-tour-ps2-decomp), which share its compiler or tools, and the compiler collection [decompme/compilers](https://github.com/decompme/compilers). They have no technical connection to this project. For projects with the same compiler as ours see [Compiler research](#compiler-research).

## Historical and architectural references

| Reference | Relevance | Limits |
|---|---|---|
| [n64decomp/perfect_dark](https://github.com/n64decomp/perfect_dark), a complete matching decompilation of *Perfect Dark* (Nintendo 64), mirrored from [ryandwyer/perfect-dark](https://gitlab.com/ryandwyer/perfect-dark) | founders of Free Radical Design came from Rare, the developer of that game. Some vocabulary is similar | **no shared code is assumed.** A similar word is no evidence about ours |
| [n64decomp/007](https://github.com/n64decomp/007), a decompilation of *GoldenEye 007* (Nintendo 64) | the same history | parts of it and of the project above were searched on 2026-12-28 for habits of the programmers. Nothing was taken |
| [Time to Split: the life and death of the Free Radicals](https://www.gamedeveloper.com/design/time-to-split-the-life-and-death-of-the-free-radicals), Game Developer, 2016 | history of the studio. It describes the first engine as written by the studio itself | journalism, not a technical source |

The *TimeSplitters* 1 and 2 projects above belong here too: they show an earlier state of the series. Functions were split, merged and renamed between the games.

## Community research and documentation

| Source | Contents | Reliability |
|---|---|---|
| [OpenRadical](https://github.com/OpenRadical), an organisation separate from the repository of the same name | `tspak` (extracts the archives of all three games), Noesis plugins, `symbol_maps` | the archive layout can be checked. The only symbol map is for *TimeSplitters 2* on the GameCube, and the origin of its names is not stated |
| [tastymorsel/tsfp_unpak](https://github.com/tastymorsel/tsfp_unpak) | extracts Future Perfect's archives | can be checked |
| [GoomiiV2/TS-ReSplit](https://github.com/GoomiiV2/TS-ReSplit) | readers for archives, models and levels, mostly of *TimeSplitters 2* | reconstructed by observation |
| [dead-game-entrepreneurs/rei-nation](https://github.com/dead-game-entrepreneurs/rei-nation) | a server for EA's former online services, with the PS2 version of this game among its titles | describes the network protocol of the PS2 version, not our library. Three of its documents were read during the work on [FESL](ROADMAP.md#4-decompile-fesl). By the project's records nothing was taken from it, and it had nothing on System Link |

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
5. **No leaked source, SDK or internal document,** and nothing derived from one. Other builds and other games [may be consulted](#other-builds-and-other-games): name the build and show the evidence in our executable. Do not attach or link such files.
6. **Nothing outside replaces verification.** A match comes from `tools/check.py`, a tested function from `tools/difftest.py`. [STANDARDS.md](STANDARDS.md) applies unchanged.

If you work on one of these projects and find it described wrongly, or credit missing, please open an issue.
