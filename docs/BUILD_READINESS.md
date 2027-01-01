# Build readiness

How far the project is from a program that behaves like the original. State of 2027-01-01, fourteenth update.

**It builds, and it runs in an emulator.** The source links into a program that starts in [xemu](https://xemu.app/), and its menus, arcade matches, map maker and story levels load and can be played offline. An experimental build with the reconstructed network library has played [System Link](#system-link) matches against the retail game. It is a reconstruction undergoing compatibility testing, not a finished game: no story level has been played to its end, and there are [known gaps](#not-shown). [SETUP.md](SETUP.md#building-a-program) has the commands.

This page is separate from the matching figures on purpose. The two answer different questions and are never combined.

## Matching is not building

| Question | What answers it |
|---|---|
| Is there source? | reconstruction: all 10,428 functions of the game and all 1,100 of the FESL network library |
| Is our code the original's code? | matching: 10,281 of 10,428 functions, 91.1% of the bytes. FESL, counted separately: 1,081 of 1,100, 91.3% |
| Does code that does not match behave the same? | tests: 6 functions of the game passed. For 141 others it is not established, and neither is it for the 19 of FESL |
| Can it be linked, and does the linked program refer to the right things? | [the build](#the-build) and [the audit of the linked program](#the-audit-of-the-linked-program) |
| Does it run? | [runs in an emulator](#runs-in-xemu), beside the original |

A matching function says nothing about the data it uses: its bytes are the same whether a variable has the right size or not. Several faults that running the program or reading its data brought to light sat in functions that match in every byte.

## The build

Repeated from a clean checkout of this repository, with its own tools:

| Step | Result |
|---|---|
| all source files compile | yes |
| the game's initial data, made from the user's executable and laid out at the original addresses | equal to the original, 0 bytes differ |
| errors planted in that data: a wrong byte, wrong pointers, a missing one, a record declared too small | all noticed |
| Microsoft's linker with `--fesl-offline` | ends with 0, no errors, no warnings, nothing forced |
| C runtime | the single-threaded one (`libc`) as in retail, nothing from the multithreaded one (`libcmt`) |
| the SDK's tool that makes an `.xbe` | ends with 0 |
| the same link without the FESL stand-ins | fails, as it should: names of FESL have no owner |
| the audit of the linked program against retail | passed: 0 faults, 0 incomplete checks |
| the link with the reconstructed FESL (`--fesl-trial`) | ends with 0. Its audit is **incomplete**, with 0 faults |

The linked program is not identical to the retail executable and is not meant to be: code and data lie at other addresses, some functions do not match, and in the normal build FESL is replaced.

## Runs in xemu

### Which program was run

The offline tests were spread over three successive builds, A, B and C. **All of them are older than this state of the source.** C was the state of the fifth update. The System Link tests used two programs of their own: S from the ninth update, and T from an earlier state of this one.

| Build | What was wrong with it |
|---|---|
| A | story level 4 stopped while loading; the map maker had too little memory; the account table was empty; retail's saves counted as damaged |
| B | the same without the fault of level 4 |
| C | these four faults corrected. The state of the fifth update |
| S | System Link only: the source of the ninth update with the whole of `src/fesl` and no stand-in. Program made on 2026-12-27, SHA-256 beginning `24b75c8fee58e71a` |
| T | System Link only: made like S, from an earlier state of this update. SHA-256 beginning `e8ca7416da53968c` |

- **S and this repository.** S was built from the source of the ninth update with the unmodified SDK 5849.15. The same program was also built from this repository at that update: everything behind the file's header is the same, byte for byte. The tests were not repeated for updates ten through thirteen, which change no network code, no library and nothing about the linking.
- **T and this repository.** This update changes a network function, `0x36010` in `src/a/netsocket.cpp`, which does not match. So System Link was tested again, in both directions, with T. **T is not the program of this update's final source.** Afterwards 11 more functions matched and some unfinished ones changed. No network function, no library and nothing about the linking changed, so the tests were not repeated. The state T was built from was never published by itself, so T cannot be rebuilt exactly from this repository.
- **The normal offline build of this state has not itself been played by the project.** It passed the static checks and the audit. Since C it changed in the points listed in the [changelog](../CHANGELOG.md): among them the SDK, a linker option, the voice modes, the keyboard's tables and sizes of variables.
- A contributor started a program of their own making, from the fifth update with the changes of [#5](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/5) and [#6](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/6). By [their report](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/pull/6) the menus, a saved profile, the beginning of a story level and an arcade match worked, without a crash. The project has not repeated that run.

**What was run.** Nearly everything was led by a script that presses buttons, with the retail game beside it under the same input.

| Test | Build | Result |
|---|---|---|
| every branch of the main menu opened and left | A | as in retail |
| all 15 arcade levels, one Deathmatch each, mostly about 30 seconds: walking, firing, being shot at | A | 15 of 15 loaded and played |
| all 13 modes, about 20 seconds each, in one level | A | 13 of 13 |
| a full 10-minute match with two players on one screen and six bots, to its results | A | scores, statistics and quitting as expected |
| a two-player match, results, rematch | A | yes |
| menu, one arcade match, offline account menu, saving, a new start | C | yes |
| all 13 story levels loaded, walked and fired in for a short while | B and C | 13 of 13. Four ran on B only, seven on C only, two on both |
| starting again from a checkpoint | B and C | in 11 of the 13 levels, the same 11 as in retail |
| map maker: free memory for a level | C | the same as in retail |
| map maker: a sample map loaded and saved under a new name | C | yes |
| profiles: retail's loaded by ours, and ours by retail | C | both ways |
| custom maps: made by one, loaded and played by the other | C | both ways |
| a person tried the game with a controller | A or B | the controls seemed right |

**How to read this**

- The arcade levels and modes were not repeated on build C or later. The changes since build A are mainly the four corrections above, more exact types, two more matching functions and small changes to three unfinished ones.
- Levels and modes were opened with the game's own cheat code, and the story was played on "easy".
- The checkpoints were not reached by playing. The test called the game's own save function in the middle of a level, in both programs. The menu and the restoring are the game's own. In one of the other two levels the player died first in both programs, and one level has no checkpoint.
- In a level the two programs drift apart after a while. Runs like these find failures that show on the screen, not small differences.
- One version of xemu (0.8.141), with a replacement for the console's BIOS and 64 MB of memory.
- The scripts that drove the emulator are not in this repository, so these runs cannot be repeated with it alone. The program itself can be built, and the static checks can be repeated.

## System Link

**Builds with the reconstructed network library have played complete System Link matches against the retail game, in both directions.** Two copies of xemu ran on one computer, joined by an emulated local network, each as a console of its own. Scripts pressed the buttons for both players. The programs are S and T of the [table above](#which-program-was-run). The table shows the matches that passed, one in each direction with each program.

| | Our build hosts, retail joins | Retail hosts, our build joins |
|---|---|---|
| match found, joined and started, the same places and health on both consoles | yes | yes |
| both players moved, were hurt, and killed each other, seen by both consoles | yes | yes |
| kills, program S | our build 8, retail 9 | our build 12, retail 4 |
| kills of the other player, program T | our build 16, retail 10 | our build 10, retail 7 |
| both consoles agree on the counts, in memory and on the score screens | yes | yes |
| functions of FESL that do not match and ran in our build | 7 of 19 | 6 of 19 |

**With S, neither direction passed at the first try.** All attempts with S:

| Host | What happened | Counted as |
|---|---|---|
| retail | **our build fell out of the match** about four minutes into it, and retail played on alone | failed |
| our build | the match ran to its end and both consoles agreed, but one player never scored a kill: the scripted players ran out of ammunition and stood in front of a wall | failed |
| retail | the test script lost its reading of one console | no result |
| retail | the test script stopped before a match began | no result |
| our build, retail | the two matches of the table above | passed |

All attempts with T:

| Host | What happened | Counted as |
|---|---|---|
| retail | the match of the table above | passed |
| our build | the match ran to its end, the connection held and both consoles agreed on the counts. But the game counted only one kill, and the players then stood still | failed |
| our build | the same with a corrected test script: the match of the table above | passed |

**The failed try with T** is put down to the test script, not to the game. The script rounded a player's health and took a tiny remainder for 0, so it treated a living player as dead and stopped shooting at them. That the script does this was shown in a simulation. That it happened in this very match is inferred, because the exact health was not recorded.

**Why our build fell out is not known, and the question is open.** The host treated it like a console that has left or has not been heard for 30 seconds. Which side fell silent, and why, was not recorded. The library, the emulator and its network, and the game itself are not told apart. It was not seen again in the passed match with S, where neither side went unheard for more than 0.1 seconds at any reading, nor in the three matches with T. A few good matches do not show that it is gone.

The program of the sixth update had passed in both directions as well. With it, one try with our build as host failed: for a moment at the end the two consoles held different counts, 10 and 11, and the score screens agreed again. The cause is not known.

The same steps were seen with the retail game on both sides, as the reference.

**Not shown**

- more than two consoles, so nothing about 16 players, and two players on one console over System Link
- a player or host who leaves, a rematch, other rules or levels chosen by the host
- that a match is never dropped, see above
- a connection with losses or delay, and other network addresses: both consoles had 0.0.0.0, in retail too
- voice, sound by ear, real hardware
- Xbox Live and everything that needs EA's former servers. The sign-in code was watched and not entered
- the network packets, which were not compared
- the 12 or 13 unmatched functions that did not run

These runs show that the two programs understood each other in this case. They do not show that the library behaves like the original everywhere. The scripts are not in this repository.

## Beside the original on an emulated processor

The program and the retail executable also ran side by side on an emulated processor, with a simple substitute for the console's kernel. Calls, arguments, results and memory were compared.

- Covered: the start, the menus, two arcade matches (one up to frame 1,300), ten story levels for 600 to 900 frames each, one of them only to frame 300, and the first screen of the map maker. Some of these runs used builds A and B.
- Apart from the faults corrected since, no function of the game differed.
- 101 of the 227 functions that did not match then were entered in these runs. **124 were never entered**, and two could not be recorded.
- Not compared: what is sent to the graphics and sound hardware.

## The audit of the linked program

Comparing functions one by one cannot see a mistake that appears only when everything is put together. `tools/linkaudit.py` therefore compares the finished program with the retail executable, place by place. [VERIFICATION.md](VERIFICATION.md#auditing-the-linked-program) explains what it checks, what makes it fail, and what it cannot see. In short:

- **The normal offline build passes:** 0 faults and 0 incomplete checks. 11,677 references at 673 places cannot be decided. All of them are on the list, each with its reason.
- **The build with the reconstructed FESL is `INCOMPLETE`, which is not a failure and not a pass.** 0 faults, but three places are undecided and on no list: `0x3AA1D0`, `0x3B1C00` and `0x3B64F0`. Each is a function that matches when it is compared by itself. Only functions that do not match call it, and in our program the compiler or linker placed it differently, so this tool cannot compare it there. The places stay open on purpose.
- One start function of the C library that only code compiled with `/GS` needs, `___security_init_cookie`, is not in the normal build. By reading, this has no effect.
- On the older builds it names the faults that running them had shown, without being told where they are: level 4, the map maker, the account table and the save keys.
- **For 1,330,419 of the 2,740,988 bytes of memory that start as zero, the size of the variables rests on our own declarations.** No code of the original shows where they end. A mistake there would stay unseen. In one series of runs on the emulated processor no access left its variable. It reached only part of them, so this is evidence from some paths and no proof.
- 0 faults does not mean equal behaviour.

## Not shown

| Open point | State |
|---|---|
| a story level from beginning to end, bosses, vehicles, all films | not tested |
| the whole campaign | not tested |
| sound | not silent, and not judged further. Nobody has compared it with the original by ear |
| real Xbox hardware | not tested |
| System Link in the normal build | not possible: it uses the stand-in. For the experimental build see [System Link](#system-link) |
| voice chat | never tried, with any build |
| online play, Xbox Live | not tested. EA's servers no longer exist |
| signing in and out | offline the menus answer. What the game does when an account signs in or out has never run |
| behaviour of 141 functions of the game that do not match | not established. Three are [known to differ slightly](KNOWN_DEVIATIONS.md) |
| the end of many variables that start as zero | see [above](#the-audit-of-the-linked-program) |

## Code

Every known function of the game, 10,428, has source, or comes out of it: `0x32830`, a loop over constructors, is produced by the compiler itself. For 10 functions and variables the name at their use differs from the one in their definition. `link.py` tells the linker which belong together, by their address.

## Global data

Most variables are only declared in the source, not defined. A build takes their contents from the user's own executable, with `tools/gendata.py`. The tool and this repository hold no values: types come from the declarations, names from `config/symbols`, and `config/data_pointers.csv` says in 73 entries why a word is a pointer or a number. The title information and the keys of the certificate also come from the user's file at build time. They are never printed or stored anywhere else.

That makes a working program possible, but it does not reconstruct the data. The executable's `.data` section holds 615,056 bytes with an initial value. This is what the source has of them, as last counted for the third update:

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

How the game's own tables should be handled in the source is undecided. Extracted data does not belong in this repository, see [LEGAL.md](LEGAL.md).

### Initial values

All definitions in our source that have a known address were compared with the original: 1,409 definitions at 1,193 addresses, 1,212,820 bytes, most of them zero. All are the same. `tools/check.py` makes this comparison as well. See [VERIFICATION.md](VERIFICATION.md#initial-values).

## Libraries

- **SDK and C runtime.** They come from the SDK, which everybody has to supply. The retail executable was linked with later fixes of five libraries: Direct3D, its graphics helpers, DirectSound, Xbox Live and voice. Since the sixth update the project uses SDK 5849.15, which has the same revisions. JizzyRivers reported this version in [#1](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1), and the project had come to it independently. [SETUP.md](SETUP.md#which-sdk) has the details.
- **FESL.** EA's network library is reconstructed in `src/fesl`: all 1,100 functions have source, 1,081 count as matches. The normal build does not use it yet. There `standins/fesl` takes its place and always answers "no connection". Only the accounts stored on the console are read, through the SDK. The stand-in was written from what our source does with the answers; where an answer follows the original library, its address stands beside it. It is **not a reconstruction**, is compared with nothing and counts for nothing.
