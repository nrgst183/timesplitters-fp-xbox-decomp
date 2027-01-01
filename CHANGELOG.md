# Changelog

Each entry is an accepted state that was published here. [How a state is accepted](docs/VERIFICATION.md#how-a-state-is-accepted) explains what that means.

## 2027-01-01, fourteenth update

**In short:** 32 more functions of the game match. For 27 of them the bytes are equal but the original wording is not known. Eight needed a special decision, listed with its reasons. Ten of the matches were helped by a published PS2 demo of the same game. This entry covers three accepted states. The first of them added no match.

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,249 (98.28%) | 10,281 (98.59%) | +32 |
| Matching bytes | 3,115,663 (89.74%) | 3,162,346 (91.08%) | +46,683 |
| Tested, not matching | 10 | 6 | -4 |
| Written, not verified | 169 | 141 | -28 |

No match was lost. 147 functions of the game are still open. FESL is unchanged: 1,081 of 1,100 functions, 109,683 of 120,136 bytes.

**New matches**

| Function | Bytes | File | Source form |
|---|---:|---|---|
| `0x1028E0` | 4,370 | `src/d/fx.c` | uncertain |
| `0xE4EA0` | 4,023 | `src/d/projmove.cpp` | uncertain, rule for unusual forms |
| `0x103A00` | 3,690 | `src/d/fx.c` | uncertain |
| `0x18EA90` | 3,653 | `src/f/objDraw.c` | uncertain, **single decision** |
| `0x1FD950` | 2,987 | `src/g/scripts1F8.c` | uncertain |
| `0x10EE10` | 2,558 | `src/d/emitter.c` | uncertain, **single decision** |
| `0x101B80` | 1,946 | `src/d/fx.c` | uncertain |
| `0x1BE870` | 1,930 | `src/f/gun.c` | uncertain |
| `0x363D90` | 1,828 | `src/h/lightBoard.c` | uncertain, **single decision** |
| `0x174120` | 1,702 | `src/e/vehicle.c` | uncertain |
| `0xC54A0` | 1,450 | `src/c/chrmove.c` | uncertain |
| `0x1D7200` | 1,356 | `src/g/scripts1D5.c` | uncertain |
| `0x2E5F20` | 1,284 | `src/l/pauseMenu.c` | uncertain |
| `0xA3E40` | 1,261 | `src/c/prop.c` | uncertain |
| `0x1FF580` | 1,254 | `src/i/scripts203.c` | uncertain |
| `0xA0130` | 1,165 | `src/c/propsys.c` | ordinary |
| `0x219CA0` | 1,129 | `src/i/scripts218.c` | uncertain, rule for unusual forms |
| `0x1FE500` | 1,051 | `src/g/scripts1F8.c` | uncertain |
| `0x126DE0` | 1,008 | `src/d/misc12.c` | uncertain |
| `0x2E0500` | 945 | `src/l/padPicture.c` | uncertain, **single decision** |
| `0xFBA60` | 780 | `src/d/hud_overlay.c` | uncertain |
| `0xE81B0` | 724 | `src/d/projmove.cpp` | ordinary |
| `0x1D1BD0` | 675 | `src/g/scripts1D5.c` | uncertain |
| `0xBCB00` | 636 | `src/c/damage.c` | uncertain, **single decision** |
| `0x131C60` | 606 | `src/d/hud.c` | uncertain |
| `0x7E800` | 559 | `src/b/menuitem.c` | uncertain |
| `0x16A0D0` | 543 | `src/e/physbody.cpp` | uncertain |
| `0x148EE0` | 508 | `src/d/hud.c` | ordinary |
| `0x333590` | 353 | `src/h/tileCells.c` | ordinary |
| `0x37ACF0` | 302 | `src/h/flyer.c` | ordinary |
| `0xD73B0` | 251 | `src/c/chr.c` | uncertain, **single decision** |
| `0x28E650` | 156 | `src/k/bosses.c` | uncertain |

"Uncertain" means `FORM UNCERTAIN`: every byte is equal, and the comment says which part of the wording is a guess. [What the label means](docs/STANDARDS.md#forms-that-leave-no-instruction).

**Exceptions and rules**

- **Six single decisions.** `0x18EA90`, `0x10EE10`, `0x2E0500`, `0xBCB00`, `0x363D90` and `0xD73B0` do not meet the source rules. The maintainer accepted each one by name, for that function only. `0xBCB00`, `0x2E0500` and `0x363D90` were listed as refused in the eighth update. The [table of exceptions](docs/STANDARDS.md#two-kinds-of-special-acceptance) gives the history of each.
- **Two matches under a new rule.** `0xE4EA0` and `0x219CA0` are the first accepted under the rule for unusual forms.
- **New rules for work submitted since 2026-12-30.** [Source standards](docs/STANDARDS.md#unusual-forms-uneven-use-and-counting) now says when an unusual form or uneven use can be accepted, and what is never accepted. Earlier decisions stay as they are.
- **Still not counted.** For some functions, among them `0x106BD0`, `0x13AB60` and `0x116EC0`, a text is known that gives every byte, but its form is not accepted.

**Corrections**

- `0x248020`, new in the thirteenth update, was published without the label `FORM UNCERTAIN`, although that entry named its guesses. It has the label now.
- `0x101B80` and `0x1028E0` leave the [known deviations](docs/KNOWN_DEVIATIONS.md), because they match. Two constructed cases for `0x4C560` and `0x4E2F0` are new there.
- The second of the three states was accepted with an outdated record: the test results listed for `0x1D1BD0` belonged to another version of its code. The checks for this repository found it, so that state was never published. The function matches now and the record is gone.

**Closer, not matching:** `0x36010`, `0x4C560`, `0x4E2F0`, `0x88430`, `0x8D040`, `0xCCAB0`, `0x104870`, `0x112A40`, `0x116EC0`, `0x133AB0`, `0x16DF60`, `0x17AEE0`, `0x17E010`, `0x189040`, `0x1E77E0`, `0x2007D0`, `0x301A90`, `0x33F7D0` and `0x369940`.

**Sources**

- **A PS2 demo of *Future Perfect*,** published on the disc of a magazine's February 2005 issue, helped with ten matches: all of the last state's eleven except `0x131C60`. For `0x219CA0`, `0x363D90` and `0xD73B0` it shows code that the Xbox version does not show. That this code was still in the Xbox source is inferred. The demo's executable has the file date 24 November 2004, about three months before the retail build.
- **Two builds of *Second Sight*** helped with `0xC54A0`, which matches now, and with `0xCCAB0`, which still differs.
- **The debugging information of a *TimeSplitters 2* demo** suggested arrays in `0x1028E0`.

[References](docs/REFERENCES.md#the-two-ps2-demos) says what was seen where, and what is our own guess. No file or code of these builds is distributed here.

**Tests**

- **System Link was tested again,** because a network function changed. Both directions passed against the retail game. With our build as host the first try failed. The cause appears to be a fault in the test script, but for that match this is inferred. [All attempts](docs/BUILD_READINESS.md#system-link). The earlier drop of our build did not come back, and its cause is still unknown. The tested program is from the second state. It was not tested again with the last 11 matches, which change no network code.
- **The normal build passes its audit.** The build with the reconstructed network library is still `INCOMPLETE`, which is not a pass: 0 faults and the same three open places.
- **One test was skipped.** This slow test plants mistakes in copies of the project and expects the verification to reject each. It was not run for the last two states: for the first of them by the maintainer's decision, for the other because the project's rules did not ask for it. The tools it tests had not changed.
- **Attempt limits.** Two were passed by one attempt each, [one of them without permission](docs/VERIFICATION.md#attempt-limits), and neither led to a match. `0x1D1BD0` had one more attempt with permission, and matches.

## 2026-12-30, thirteenth update

The mounted gun routine `0x248020` in `src/j/turret3.c` now matches all 1,230 bytes. The source keeps the drive force alive after torque handling ends. The exact block boundary and the two early exits are guesses.

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,248 | 10,249 of 10,428 | +1 |
| Matching bytes | 3,114,433 | 3,115,663 of 3,472,036 | +1,230 |
| Tested, not matching | 10 | 10 | 0 |
| Written, not verified | 170 | 169 | -1 |

No earlier match changed. FESL remains at 1,081 of 1,100 functions and 109,683 of 120,136 bytes.

Three functions still differ. `0x54730` comes closer in the capsule calculations. `0x13450` keeps the trail directions alive across the draw pass, and `0x18EA90` keeps the drawing matrix alive through its last use. The latter correction leaves the emitted code unchanged. Seeded tests for these functions remain inconclusive.

The differential tester now checks the bytes written by the lobby routine `0x2EDCE0` in both versions. Its self-test checks for extra writes, missing writes and wrong values.

The [offline audit](docs/BUILD_READINESS.md) passed. The network audit still has three undecided locations and zero reported faults. System Link was not retested. The earlier guest disconnect remains open.

## 2026-12-29, twelfth update

Twelve more game functions match the retail executable. Two FESL functions that already compiled to identical bytes now count after review. No earlier match was lost.

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,236 (98.16%) | 10,248 (98.27%) | +12 |
| Matching bytes | 3,104,292 (89.41%) | 3,114,433 (89.70%) | +10,141 |
| Tested, not matching | 11 | 10 | -1 |
| Written, not verified | 181 | 170 | -11 |

Of the 180 still open, ten passed the recorded tests. The quaternion function `0x150960` moved from tested to matching.

| Game function | Bytes | Source | Form |
|---|---:|---|---|
| `0x13A50` | 1,112 | `src/a/fxdraw.c` | ordinary |
| `0x3F050` | 750 | `src/a/block.c` | ordinary |
| `0x744F0` | 132 | `src/b/menu.c` | ordinary |
| `0x783D0` | 208 | `src/b/menu.c` | uncertain. Two ways of grouping the bottom edge of the last item give the same bytes |
| `0xC2090` | 3,237 | `src/c/pickup.c` | ordinary |
| `0xC45F0` | 266 | `src/c/chrmove.c` | ordinary |
| `0x150960` | 861 | `src/e/quat.c` | ordinary |
| `0x167540` | 571 | `src/e/physbody.cpp` | ordinary |
| `0x242780` | 1,049 | `src/j/kind1b2.c` | ordinary |
| `0x2DAD90` | 497 | `src/l/spinner.c` | ordinary |
| `0x332490` | 197 | `src/h/tileCells.c` | uncertain. The tile kind is read twice. Another table or a helper gives the same bytes |
| `0x341A40` | 1,261 | `src/h/screenText.c` | ordinary |

**FESL.** The count goes from 1,079 to 1,081 of 1,100 and from 108,905 to 109,683 of 120,136 bytes. The counter in `src/fesl/secure.c` (`0x3C1F80`, 451 bytes) and the character loads in `src/fesl/tagfield.c` (`0x3BA270`, 327 bytes) both carry the label `FORM UNCERTAIN`. The 19 remaining functions differ.

**Correction to the eleventh update.** We understated the uncertainty in `0xC38F0`. It extends to the parentheses in `wallContains` and `DOT` and the order of the factors in the normal. Trying reduced copies led to this spelling. Even the use of a macro is a guess. [Attempt limits](docs/VERIFICATION.md#attempt-limits) gives the figures and review decisions for all five unauthorized overruns, including both FESL functions.

**Credits.** The June preview of *Second Sight* helped with quaternion interpolation and menu height, and suggested helpers for textures and controller input. Debug declarations from a *TimeSplitters 2* demo suggested drawing both edges of a trail directly. [References](docs/REFERENCES.md) separates those clues from what the retail code shows.

**Still open.** Four revised functions (`0x141E30`, `0x18EA90`, `0x21E6D0` and `0x301A90`) still differ. All twelve seeded tests were inconclusive. In a separate test with substitute callees, 600 observations agreed, but the test missed one deliberately changed multiply at `0x21F3CE`. None of the four counts as tested. The [network audit](docs/BUILD_READINESS.md) still has three open places. System Link was not retested.

## 2026-12-28, eleventh update

**In short:** two more functions of the game match. One of them builds on a clue from [JizzyRivers](https://github.com/JizzyRivers).

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,234 (98.14%) | 10,236 (98.16%) | +2 |
| Matching bytes | 3,103,657 (89.39%) | 3,104,292 (89.41%) | +635 |
| Tested, not matching | 12 | 11 | -1 |
| Written, not verified | 182 | 181 | -1 |

No match was lost. 192 functions of the game are still open. FESL is unchanged: 1,079 of 1,100.

**New matches**

| Function | Bytes | File | What is uncertain |
|---|---:|---|---|
| `0xC38F0` | 534 | `src/c/chrmove.c` | one pair of brackets |
| `0x71BE0` | 101 | `src/b/menu.c` | that the function returns the menu it changed |

The bytes of both are equal. How the original was written at these places is not known, so both are marked `FORM UNCERTAIN`.

- **`0x71BE0`:** JizzyRivers [found](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1#issuecomment-8085042603) that the second store goes through a variable of its own, which gave the exact size and 91 of 101 bytes. That is part of the match. The rest is that the function returns the menu. The original has it in the right register at both ends, but none of the 33 direct calls reads it.
- **`0xC38F0`:** the height of a floor is worked out in a helper function. That there is one, how it gets x and z, and its loop had been read from the retail executable before any outside project was consulted. Its three points and two arrays follow the debugging information of a published *TimeSplitters 2* demo. The last steps to the match came from work on the compiler. [Who contributed what](docs/REFERENCES.md#what-outside-work-has-contributed). One pair of brackets is needed for the bytes. It groups a value as a person might, but something else may have stood there.

**Not repeated for this update:** the System Link tests. They belong to the ninth update, and so does the [unexplained drop](docs/BUILD_READINESS.md#system-link), which is still open. No tool, network code or library changed. The normal build passes its audit. The one with the reconstructed network library is still incomplete, which is not a pass: 0 faults and the same three open places.

## 2026-12-28, tenth update

**In short:** two more functions of the game match. One of them was suggested by comparison with an earlier game of the same studio, and the reference policy now says what may be consulted.

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,232 (98.12%) | 10,234 (98.14%) | +2 |
| Matching bytes | 3,101,448 (89.33%) | 3,103,657 (89.39%) | +2,209 |
| Tested, not matching | 12 | 12 | 0 |
| Written, not verified | 184 | 182 | -2 |

No match was lost. 194 functions of the game are still open. FESL is unchanged: 1,079 of 1,100.

**New matches**

| Function | Bytes | File | What made it match |
|---|---:|---|---|
| `0x12A590` | 1,279 | `src/d/glass.c` | a length is worked out in place, not in a helper function |
| `0x97C00` | 930 | `src/c/objinst.c` | a list with one place is cleared with `memset` |

**How `0x97C00` was found:** comparison with two development builds of *Second Sight*, an earlier game of the same studio, suggested looking at one field. The retail executable of *Future Perfect* supports the result by itself: it fills that field as a list, in a loop that runs once. No code and no names were taken.

**Reference policy changed:** development builds, prototypes, published demos and other related executables may now be consulted for comparison. Before, unreleased builds were excluded. Leaked source code, leaked SDKs and copying other projects' code stay excluded, and no such files are distributed here. [What was consulted, and how each build was checked](docs/REFERENCES.md#other-builds-and-other-games).

**Files, no match depends on it**

- `src/d/explosion.c` is now part of `src/d/projmove.cpp`. The addresses of their functions alternate, and one of them takes its argument in a register, so they were probably compiled together.
- Three functions moved from `src/b/menu.c` to `src/b/menuitem.c` for a similar reason. `src/b/menuitem.h` is new.
- `src/m/itemMenus.c` no longer needs a compiler switch of its own.
- Where the original's own files began and ended is not known.

**Tools:** `callconv.py` no longer takes a register for an argument in some cases where only a part of it had been set.

**Not repeated for this update:** the System Link tests. They belong to the ninth update, and so does the [unexplained drop](docs/BUILD_READINESS.md#system-link), which is still open. No network code, library or linking changed. The normal build passes its audit. The one with the reconstructed network library is still incomplete, which is not a pass: 0 faults and the same three open places.

## 2026-12-28, ninth update

**In short:** 14 more functions of the game match, and one known deviation is gone. System Link was tested again. It passed in both directions, but our build fell out of one match, and the cause is not known.

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,218 (97.99%) | 10,232 (98.12%) | +14 |
| Matching bytes | 3,097,157 (89.20%) | 3,101,448 (89.33%) | +4,291 |
| Tested, not matching | 15 | 12 | -3 |
| Written, not verified | 195 | 184 | -11 |

No match was lost. 196 functions of the game are still open. FESL is unchanged: 1,079 of 1,100. The known bytes of the game grew by 40, to 3,472,036, because the ends of four functions were uncertain before.

**New matches**

| Function | Bytes | File | Remark |
|---|---:|---|---|
| `0x295530` | 1,275 | `src/k/boss81.cpp` | was a [known deviation](docs/KNOWN_DEVIATIONS.md) |
| `0x28DA10` | 821 | `src/k/bosses.c` | its text is unchanged: three files became one, see below |
| `0x9B900` | 468 | `src/c/pathnode.c` | |
| `0x0A5820` | 464 | `src/c/prop.c` | form uncertain |
| `0x356620` | 415 | `src/h/netClients.c` | |
| `0x19A130` | 329 | `src/f/frontOnline.c` | form uncertain |
| `0x022040` | 205 | `src/a/state.c` | form uncertain |
| `0x3445E0` | 127 | `src/h/screenText.c` | |
| `0x308340` | 114 | `src/m/mapTiles.c` | |
| `0x2743A0` | 33 | `src/j/players2.c` | |
| `0x3D18C8`, `0x3D18E8`, `0x3D1908`, `0x3D192B` | 10 each | `src/a/netsocket.cpp`, `src/a/friendlist.cpp` | made by the compiler, for exceptions |

**Form uncertain:** the bytes of these three are equal, but how the original was written is not known. The comments say what is shown and what is a guess.

**One file for the bosses:** `boss1.c`, `arena28E.c` and `boss14.c` are now `src/k/bosses.c`. A register that one function hands to another shows that this code was compiled together. It does not show where the original's own files began and ended. `0x28DA10` was named in the last update as refused for its form. It now matches with its accepted text, not with the refused one.

**System Link, tested again** because network code changed (`0x356620`): one complete match in each direction against the retail game, with the same results on both consoles. Each direction needed more than one try. **In one failed try our build fell out of a match that the retail game hosted. The cause is not known.** [All attempts and limits](docs/BUILD_READINESS.md#system-link).

**Tools:** `check.py` now compares functions that the compiler makes for exceptions, together with the tables they lead to. `linkaudit.py` now compares such functions in the finished program as well. It also takes the recorded length of seven matching functions for which it had none. Five of them had not been compared in the finished program and stood on its list of open places: `0x177C20`, `0x1B1CE0`, `0x1C51E0`, `0x1C6AA0` and `0x3257A0`. The other two had been: `0x3AFD0` in part (252 of 318 bytes), `0x2257D0` completely. The bytes of all seven had already been compared one by one by `check.py`. `callconv.py` names places that look like a call but that it cannot read.

**Audits:** the normal build passes. The one with the reconstructed network library is still incomplete, which is not a pass: 0 faults and the same three open places.

## 2026-12-27, eighth update

**In short:** seven more functions of the game match, among them one of 7,567 bytes.

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,211 (97.92%) | 10,218 (97.99%) | +7 |
| Matching bytes | 3,084,588 (88.84%) | 3,097,157 (89.20%) | +12,569 |
| Tested, not matching | 17 | 15 | -2 |
| Written, not verified | 200 | 195 | -5 |

No match was lost. 210 functions of the game are still open. FESL is unchanged: 1,079 of 1,100.

**New matches**

| Function | Bytes | File | What is uncertain |
|---|---:|---|---|
| `0x2AB550` | 7,567 | `src/k/pillars.c` | the same colour worked out twice |
| `0x25FB70` | 2,102 | `src/j/chrsight.c` | a store written in two branches (**exception**) |
| `0x814B0` | 1,228 | `src/c/texture.c` | two coordinates handed on as one record |
| `0x32EB00` | 667 | `src/m/preview.c` | four vectors that start at 0, which nothing reads |
| `0x24CF60` | 549 | `src/j/boss.c` | one field written in two ways (**exception**) |
| `0x1F2380` | 329 | `src/g/scripts1EA.c` | a store written in two branches (**exception**) |
| `0x31A130` | 127 | `src/m/tileLight.c` | a question with two equal branches (**exception**) |

**How certain are they?** The bytes are equal. How the original was written at these places is **not** known. All seven are marked `FORM UNCERTAIN`, and the comments say what the original shows and what is a guess.

**Exceptions:** four of the seven do not meet the [source rules](docs/STANDARDS.md#forms-that-leave-no-instruction). The maintainer accepted them by name. `0x5ADC0` and `0x750F0`, which matched before, are now listed as exceptions too. The rules themselves have not changed.

**Not counted:** for five functions a text is known that gives every byte, but its form is not accepted: `0x114880`, `0xBCB00`, `0x28DA10`, `0x2E0500` and `0x363D90`. They stay open.

**Other changes**

- `0x13D4C0` has a plainer text and still matches. `0x133AB0` is nearer to the original, but does not match.
- `0xAFF10` takes a number that it does not read: its only caller hands it a 0.
- New in the [oddities of the original](docs/QUIRKS.md): in five groups of marks from which one is chosen by chance, the last entry is never chosen. That this was a mistake is a guess.

**Not repeated for this update:** the System Link tests. They belong to the sixth update. No network code, library or linking changed. The normal build passes its audit. The one with the reconstructed network library is still incomplete, which is not a pass: 0 faults and the same three open places.

## 2026-12-27, seventh update

**In short:** seven more functions of the game match. Three of them go back to [JizzyRivers](https://github.com/JizzyRivers).

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,204 (97.85%) | 10,211 (97.92%) | +7 |
| Matching bytes | 3,075,240 (88.57%) | 3,084,588 (88.84%) | +9,348 |
| Tested, not matching | 17 | 17 | 0 |
| Written, not verified | 207 | 200 | -7 |

No match was lost. 217 functions of the game are still open. FESL is unchanged: 1,079 of 1,100.

**New matches**

| Function | Bytes | File | From |
|---|---:|---|---|
| `0x240C50` | 6,363 | `src/j/mapSetup.c` | the project |
| `0x9DEB0` | 931 | `src/c/pathnode.c` | text found by JizzyRivers ([#1](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1)) |
| `0xA3500` | 902 | `src/c/propcreate.c` | the project |
| `0x2D5F40` | 579 | `src/l/setupMenu.c` | the project |
| `0x32EF60` | 369 | `src/m/preview.c` | the project |
| `0x31E490` | 124 | `src/m/mission.c` | JizzyRivers ([#3](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/3)) |
| `0xF89E0` | 80 | `src/d/puff.c` | JizzyRivers ([#4](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/4)) |

**How certain are they?** The bytes are equal. How the original was written at these places is **not** known: each match needs something that the compiler dropped, such as a value nobody reads. The comments are marked `FORM UNCERTAIN` and say what the original shows, what is a guess and what else gives the same bytes.

**Source rule changed**

- All seven texts, or texts like them, had been refused or held back before. The rules did not allow for unused code that the original may well have contained. [Source standards](docs/STANDARDS.md#forms-that-leave-no-instruction) now says when such a form is accepted, and what is still refused.
- `0x9DEB0` does not meet the new rule in every point. The maintainer accepted it as a single exception, against the advice of the review.

**Not repeated for this update:** the System Link tests. They belong to the sixth update. No network code, library or linking changed. The normal build passes its audit, and the one with the reconstructed network library is still incomplete, with 0 faults and the same three open places.

**README:** the progress of the FESL library has its own bars.

## 2026-12-27, sixth update

**In short:** the game's network library is reconstructed, and a build with it has played System Link matches against the untouched retail game.

| | What it means | Game | FESL network library |
|---|---|---:|---:|
| **Reconstruction** | source exists | 10,428 of 10,428 | 1,100 of 1,100 |
| **Byte matching** | the source compiles to the original's bytes and is counted | 10,204 of 10,428 | 1,079 of 1,100 |
| **Runtime** | seen to work in the running program | offline play, tested with earlier builds | System Link, one match in each direction |

These are three different questions, and none answers another.

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,203 (97.84%) | 10,204 (97.85%) | +1 |
| Matching bytes | 3,075,050 (88.57%) | 3,075,240 (88.57%) | +190 |
| Tested, not matching | 17 | 17 | 0 |
| Written, not verified | 208 | 207 | -1 |

| FESL network library, counted separately | Before | Now |
|---|---:|---:|
| Matching functions | 0 of 895 | 1,079 of 1,100 (98.1%) |
| Matching bytes | 0 of 114,138 | 108,905 of 120,136 (90.7%) |
| Identical bytes, not counted | - | 2 functions, 778 bytes |
| Written, not matching | - | 19 functions, 10,453 bytes |

No match was lost. 224 functions of the game are still open.

**The network library**

- All of FESL 1.4, EA's network library, has source in `src/fesl` and `include/fesl`: connections, messages, accounts, friends, clans, statistics, encryption, and everything System Link uses. Of the 491 functions of that part, 484 match.
- Two functions have identical bytes and are not counted (`0x3C1F80`, `0x3BA270`): finding them took more attempts than the project's rules allow.
- The list of FESL functions grew from 895 to 1,100. 201 had been missing, and 4 came from the list of SDK functions. This is a correction, not progress.
- The library is not licensed by this project. [LICENSE.md](LICENSE.md) says so now. No license to the underlying third-party material is granted by this project.

**System Link against the retail game**

- Two copies of xemu on one computer, ours on one side and the retail game on the other. Each found the other, joined, fought and reached the results. In both of these runs the consoles agreed on every count at the end.

  | Host | Kills, our build | Kills, retail |
  |---|---:|---:|
  | our build | 20 | 17 |
  | retail | 8 | 14 |

- The first try with our build as host failed one step and was repeated: as the match ended, the memory of the retail console held 11 kills for its player, ours 10. Both score screens then showed 10. Why is not known, and it gave no sign of a fault in our program.
- The program was built from the source of this state, with its SDK. Earlier runs with an earlier program gave the same picture.
- This is an [experimental build](docs/SETUP.md#with-the-reconstructed-network-library). Its audit is **incomplete**: no fault was found, and three places cannot be decided (`0x3AA1D0`, `0x3B1C00`, `0x3B64F0`). That is neither a pass nor a failure. The normal build still uses a stand-in that is always offline.
- Not tested: more than two consoles, players who leave, a rematch, bad connections, voice, Xbox Live, real hardware. [All limits](docs/BUILD_READINESS.md#system-link).

**Contributions by [JizzyRivers](https://github.com/JizzyRivers)**

- `0xFA3B0`, the television snow (190 bytes, `src/d/hud_overlay.c`, [#2](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/2)). It is the first match from outside the project and the only new match of the game's own code in this update.
- **Voice modes** ([#5](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/5)): the names of voice chat and loopback were exchanged, in the source and in the list of names alike. Everything matched, but a program built from it would have played players' own voices back to them. Nobody has tried a headset with the correction yet.
- **`/opt:icf`** ([#6](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/6)): the linker now joins equal read-only data as it did for retail. Together with the libraries below and #5, this removed most differences the audit listed in library code.
- The report that retail was linked with SDK **5849.15** ([#1](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1)), with the evidence in the executable.

**SDK: action needed if you build programs**

- The project now uses SDK **5849.15**, unmodified. Its libraries have the revisions that retail was linked with. Before, it used 5849.1.
- `link.py` checks your files against `config/sdk.csv` and links with nothing else. It refuses 5849.1 and other versions. `python tools/sdk.py` tells which files differ. [Which SDK](docs/SETUP.md#which-sdk)
- No match depends on the change.
- Comparing functions with `check.py` and `verify.py` is not affected. The compiler is the same.

**Faults corrected**

- On-screen keyboard: in the full keyboard the space key typed a `1`, and some signs could not be reached. Six tables of characters had been written as strings, which end too early. The function matched in every byte, so only reading the data showed it.
- Eight variables, and the room behind three others, have the size that the original uses. No effect in the game had been seen.

**Tools**

- `linkaudit.py` counts what it cannot decide. A place that is neither right nor explained in `config/linkaudit_known.csv` makes the audit incomplete, with exit code 2. Earlier versions reported 0 faults without saying this. It also finds exchanged functions and constants, and addresses at places that are not aligned. It runs one at a time and waits for free memory.
- New: `sdk.py` checks your SDK files, `fesl.py` shows the state of the library, `copies.py` settles functions the linker merged, `verdict.py` calls a check passed only when its exit code and its own result agree.
- `check.py` compares static variables and refuses unknown compiler flags in a source file. All files are compiled with `/ML`, the single-threaded runtime of the original. No function changed by it.
- Known limit: `fesl.py` run alone ends with exit code 1, see [Verification](docs/VERIFICATION.md).

**Project**

- The project's own work is licensed under MIT, with a limited scope: [LICENSE.md](LICENSE.md). The game and the reconstructed game code are not covered.
- [CONTRIBUTING.md](CONTRIBUTING.md): small finished fixes need no claim, a pull request may start from an older state, and what happens after a merge is described.

## 2026-12-25, fifth update

| Game code | Before | Now | Change |
|---|---:|---:|---:|
| Matching functions | 10,200 (97.81%) | 10,203 (97.84%) | +3 |
| Matching bytes | 3,073,045 (88.51%) | 3,075,050 (88.57%) | +2,005 |
| Tested, not matching | 17 | 17 | 0 |
| Written, not verified | 210 | 208 | -2 |
| Not written | 1 | 0 | -1 |

No match was lost, and the totals are unchanged: 10,428 functions, 3,471,996 bytes. FESL has not been started: 0 of 895 functions.

**New matches**

- `0x145890` (1,092 bytes, `src/e/lockView.c`) and `0x244B20` (865, `src/j/kind1b2.c`).
- `0x32830` (48 bytes) is a loop over constructors that the compiler produces by itself. It came out of our source before, but was not counted. The tool now recognises it, and only it, when every byte agrees. So two of the three are functions that somebody had to solve.

**Milestone: it runs**

- The linked program starts in the xemu emulator. Menus, arcade matches, the map maker and all story levels load and can be played offline, with known gaps. [Build readiness](docs/BUILD_READINESS.md#runs-in-xemu) lists each test, the build it was done with, and what has not been shown.

**Faults found by running it, all corrected**

- Story level 4 stopped while loading: a record of 120 bytes had been declared as a single number, in `src/g/scripts1DE.c`.
- The map maker had 569,760 bytes less memory than in the original: `src/l/mapFind.c` had the name of a function where the original has the number `0x8E800`.
- The table of the object that is told about accounts was empty in the generated data.
- Profiles saved by the retail game counted as damaged, because the program carried the SDK's test keys. The keys are now taken from your own executable when you build.
- The link used the multithreaded C runtime. It now uses the single-threaded one, as retail does. This was the known fault of the previous update.

The first two sat in functions that match in every byte. A match says nothing about data.

**Source**

- More exact types: the map file (`src/m/mapFile.h`), three fields of the player, the objects that listen to the online library as C++ classes, read-only tables, and several shared variables.
- `src/a/swizzle.cpp` uses the SDK's own class by including its header, instead of a class of ours.
- Three unfinished functions are closer to the original: `0x1FE500`, `0x103A00` and `0x4C560`.
- The FESL stand-in reads the accounts stored on the console. It is still always offline.

**Tools**

- New: `linkaudit.py` compares the linked program with the retail executable, and `test_linkaudit.py` tests it with planted mistakes. [What it can and cannot see](docs/VERIFICATION.md#auditing-the-linked-program).
- `link.py`, `gendata.py`, `test_gendata.py` and the list of `linkaudit.py` write only below `build/` and refuse any other place, because their output holds contents of the game.
- `test_gendata.py` also looks for records that are declared shorter than the original uses them.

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
- All source files link into one program for the first time, see [Build readiness](docs/BUILD_READINESS.md). Whether it runs has not been verified for this state. The link has a known fault: it uses the multithreaded C runtime, retail the single-threaded one.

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
