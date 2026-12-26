# Build readiness

How far the project is from a program that behaves like the original. State of 2026-12-25, fifth update.

**It builds, and it runs in an emulator.** The source links into a program that starts in [xemu](https://xemu.app/), and its menus, arcade matches, map maker and story levels load and can be played offline. It is a reconstruction undergoing compatibility testing, not a finished game: no story level has been played to its end, and there are [known gaps](#not-shown). [SETUP.md](SETUP.md#building-a-program) has the commands.

This page is separate from the matching figures on purpose. The two answer different questions and are never combined.

## Matching is not building

| Question | What answers it |
|---|---|
| Is our code the original's code? | matching: 10,203 of 10,428 functions, 88.6% of the bytes |
| Does code that does not match behave the same? | tests: 17 functions passed. For 208 others it is not established |
| Can it be linked, and does the linked program refer to the right things? | [the build](#the-build) and [the audit of the linked program](#the-audit-of-the-linked-program) |
| Does it run? | [runs in an emulator](#runs-in-xemu), beside the original |

A matching function says nothing about the data it uses: its bytes are the same whether a variable has the right size or not. Two of the faults that running the program brought to light sat in functions that match in every byte.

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
| the same link without the FESL stand-ins | fails, as it should: 78 names of FESL have no owner |
| the audit of the linked program against retail | 0 faults |

The linked program is not identical to the retail executable and is not meant to be: code and data lie at other addresses, some functions do not match, and FESL is replaced.

## Runs in xemu

**Which program was run.** The tests were spread over three successive builds. The newest one, called C here, is the one this repository produces: a build from a clean checkout has the same code and data as C, byte for byte. They differ only in the header, which holds times, hashes and names of folders.

| Build | What was wrong with it |
|---|---|
| A | story level 4 stopped while loading; the map maker had too little memory; the account table was empty; retail's saves counted as damaged |
| B | the same without the fault of level 4 |
| C | these four faults corrected. **This is the published state** |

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

- The arcade levels and modes were not repeated on build C. The changes since build A are mainly the four corrections above, more exact types, two more matching functions and small changes to three unfinished ones.
- Levels and modes were opened with the game's own cheat code, and the story was played on "easy".
- The checkpoints were not reached by playing. The test called the game's own save function in the middle of a level, in both programs. The menu and the restoring are the game's own. In one of the other two levels the player died first in both programs, and one level has no checkpoint.
- In a level the two programs drift apart after a while. Runs like these find failures that show on the screen, not small differences.
- One version of xemu (0.8.141), with a replacement for the console's BIOS and 64 MB of memory.
- The scripts that drove the emulator are not in this repository, so these runs cannot be repeated with it alone. The program itself can be built, and the static checks can be repeated.

## Beside the original on an emulated processor

The program and the retail executable also ran side by side on an emulated processor, with a simple substitute for the console's kernel. Calls, arguments, results and memory were compared.

- Covered: the start, the menus, two arcade matches (one up to frame 1,300), ten story levels for 600 to 900 frames each, one of them only to frame 300, and the first screen of the map maker. Some of these runs used builds A and B.
- Apart from the faults corrected since, no function of the game differed.
- 101 of the 227 functions that did not match then were entered in these runs. **124 were never entered**, and two could not be recorded.
- Not compared: what is sent to the graphics and sound hardware.

## The audit of the linked program

Comparing functions one by one cannot see a mistake that appears only when everything is put together. `tools/linkaudit.py` therefore compares the finished program with the retail executable, place by place. [VERIFICATION.md](VERIFICATION.md#auditing-the-linked-program) explains what it checks, what makes it fail, and what it cannot see. In short:

- On this state it reports **0 faults**.
- On the older builds it names the faults that running them had shown, without being told where they are: level 4, the map maker, the account table and the save keys.
- **For 1,326,887 of the 2,740,988 bytes of memory that start as zero, the size of the variables rests on our own declarations.** No code of the original shows where they end. A mistake there would stay unseen.
- 0 faults does not mean equal behaviour.

## Not shown

| Open point | State |
|---|---|
| a story level from beginning to end, bosses, vehicles, all films | not tested |
| the whole campaign | not tested |
| sound | not silent, and not judged further. Nobody has compared it with the original by ear |
| real Xbox hardware | not tested |
| System Link and online play | not possible: both need FESL |
| signing in and out | offline the menus answer. What the game does when an account signs in or out has never run |
| behaviour of 208 functions that do not match | not established. Four are [known to differ slightly](KNOWN_DEVIATIONS.md) |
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

All definitions in our source that have a known address were compared with the original: 1,035 definitions at 978 addresses, 1,170,079 bytes, most of them zero. All are the same. `tools/check.py` makes this comparison as well. See [VERIFICATION.md](VERIFICATION.md#initial-values).

## Libraries

- **SDK and C runtime.** They come from the SDK, which everybody has to supply. The retail executable was linked with later fixes of five libraries than the SDK 5849 examined here has: Direct3D, its graphics helpers, DirectSound, Xbox Live and voice. A few of their functions therefore differ from retail in our program, and the audit lists them as differences between versions.
- **FESL.** Our source needs 78 names of EA's network library, for which neither source nor a library file exists here. `standins/fesl` takes its place in a local build and always answers "no connection". Only the accounts stored on the console are read, through the SDK. It was written from what our source does with the answers; where an answer follows the original library, its address stands beside it. It is **not a reconstruction**, is compared with nothing and counts for nothing. FESL itself is planned as a later step, see the [roadmap](ROADMAP.md#4-decompile-fesl).
