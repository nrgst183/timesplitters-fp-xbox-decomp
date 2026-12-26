# Verification

| Tool | What it establishes |
|---|---|
| `check.py` | compiles source with the original compiler and compares each function with the original, with every call target, data address and literal resolved and verified |
| `verify.py` | everything at once, against the accepted lists: no match lost, no tested function changed, figures and links in order |
| `difftest.py` | runs our function and the original's on the same inputs in an emulator |
| `analyze.py` | types, layouts, signatures and globals that contradict each other, from clang's view of the source |
| `callconv.py` | what the original's code says about a function's arguments and result |
| `codemap.py` | which bytes of a function are code and which are jump tables |
| `disasm.py` | disassembles the original at an address |
| `libcheck.py` | which SDK library functions are in the executable, byte for byte |
| `progress.py` | the progress figures |
| `gendata.py` | the game's initial data as an object file, made from your own executable and compared with it |
| `test_gendata.py` | that this comparison notices wrong bytes, wrong pointers and records that are too short |
| `link.py` | that all source files link into one program. Not that it runs |
| `linkaudit.py` | that the linked program refers to the same things as the retail executable, as far as the original shows it. Not that it behaves the same |
| `test_linkaudit.py` | that this audit notices planted mistakes |
| `pak.py` | lists the contents of one of the game's archives |

Each tool explains its options at the top of its file. Exit codes of `verify.py` and `difftest.py`: 0 passed, 1 a problem or a difference, 2 incomplete.

## Results of `check.py`

| Result | Meaning |
|---|---|
| `MATCH` | identical, addresses included |
| `DIFF` | different, or a reference could not be verified (`unknown symbols`) |
| `SHORT` | identical as far as it goes, but the original function is longer |
| `PADDING` | the last bytes of the function differ |
| `DUPLICATE` | another file already has this function |
| `ALIAS`, `SHARED` | a further copy that is known and explained in `config/`. Counted once |
| `NOADDR` | our helper has no counterpart in the original, usually because it was inlined there |

The command ends with exit code 1 as long as any function in the file does not match. That is normal for a file with unfinished functions. Compare the list, or run `verify.py`.

`python tools/check.py -v src/x/file.c function` prints the bytes of both sides.

`python tools/check.py src/x/file.c` compiles one file and takes a second or less. `--all` compares everything.

## Initial values

A function matches whatever its variables start with, so initial values need a check of their own.

- `check.py` compares every variable that our source defines and whose address in the original is known. A difference is reported as `DATA`.
- This includes variables without an initial value in our source. They start with 0, so the original has to start with 0 as well. Earlier versions of the tool left them out.
- For each published state, a separate program that is not in this repository repeats the comparison.
- Variables that are only declared are not compared here. `gendata.py` takes their contents from the original. [Build readiness](BUILD_READINESS.md) says how many there are.

## Differential tests

```
python tools/difftest.py src/x/file.c function --seed 1
```

Both versions run inside the original's memory image. Memory that the image does not hold is made up, the same for both. Compared are the result, everything written outside the stack, and the registers a function must preserve.

| Verdict | Meaning |
|---|---|
| `SAME` | at least 50 conclusive runs, no limit reached, at least 90% of both versions executed, no difference |
| `DIFFERENT` | at least one run differs. The output shows where |
| `INCOMPLETE` | anything else, with the reason. **This is not a pass** |

A run in which made-up code changes itself, reached through a made-up pointer, is reported and counts neither as the same nor as a difference, unless it happens on one side only.

One seed is not enough: use 1, 77 and 5303. `SAME` with all three is evidence that the two behave alike, not a proof. Made-up inputs rarely look like real game data, so many functions can only be run in part. For those, the verdict stays `INCOMPLETE`, and the function counts as "written, not verified" however many of its runs agreed.

`--record` adds a function that passes to `config/equivalent.csv`. The entry is tied to the exact code: after any change to that code the test has to be made again.

`python tools/difftest.py --selftest` tests the tester. It compares functions with deliberate mistakes from `tests/diff/` and expects each one to be noticed.

## Auditing the linked program

```
python tools/linkaudit.py build/link
```

Every function can match and the program can still be wrong. A function that clears a record of 120 bytes compiles to the same code whether the source declares 120 bytes or 4; with 4, it overwrites its neighbours once the program is linked. `linkaudit.py` looks for faults of this kind. It compares the finished program with the retail executable, instruction by instruction and word by word, and takes what is right from what the original's code does with a value.

| What it checks | Example of a fault |
|---|---|
| **References in code and data**: does the same instruction, or the same word of a table, lead to the same thing? | an offset that is 4 too large |
| **Address or number**: a value that the original multiplies or passes as a size is a number, one that it reads through or calls is an address | the name of a function where the original has a size (map maker) |
| **Size and borders of variables**: a length that is copied or cleared, a loop's end, the largest offset. All of it has to lie in one object | a record declared as a single number (story level 4) |
| **Data with an initial value, and data that starts as zero** | a value that is lost |
| **Tables of functions**, also those of C++ classes | an empty or exchanged entry (account table) |
| **Start**: the functions that run before and after the game, in their order, and the header: stack, libraries, certificate | keys that make saves unreadable (retail's profiles) |

**How far it is independent.** It does not use the declared types, `gendata.py`, `link.py` or their lists. It reads the two programs, the linker's map and relocations, the symbols of the object files, and our names. A name is treated as a claim, which every reference tests. The starts and sizes of the original's functions come from `config/functions.csv`, which was corrected in the course of this project.

**What makes it fail, and what is only a warning**

| In the output | Exit code |
|---|---|
| `FAULTS`: a difference that nothing explains, in functions that are listed as matching, in data, in the borders of variables, in the header | 1 |
| `INCOMPLETE`: something could not be read | 1 |
| differences in the SDK's libraries, whose version differs from retail's: 111 in this state | 0 |
| differences in functions that do not match: 1 in this state | 0 |
| `doubtful`: places a person should read, 5,094 in this state. Most are addresses or lengths that only our own declaration supports | 0 |
| `declaration` and `undecided` in the counts | 0 |

So exit code 0 means "no fault found", not "no difference". The last lines of the output repeat these numbers. `--list build/audit.csv` writes every finding to a file; it holds values of the game, so other places are refused.

**How it was tested**

- `test_linkaudit.py` makes two small programs and plants nine kinds of mistakes. Each has to be named, and the correct program has to pass.
- It was run on two older builds with known faults. It named every one: the record of story level 4, the number in the map maker, the empty account table, and the three keys that made retail's saves unreadable. No address of these faults is written in the tool. An early version missed the record of level 4, so its rules for lengths were extended in general; the older builds therefore show that the rules work, but were not a blind test of that case.
- Blind test: of 40 mistakes planted at random places, 33 were reported as faults, 3 only in the weaker lists, and **4 were not seen at all**. Three of these four were variables in zero-initialised memory that had been moved together with all references to them.

**What it cannot see**

- **The end of many variables that start as zero.** For 1,326,887 of 2,740,988 bytes, no code of the original shows how long the variable is, so our declaration stands alone.
- Values for which the original offers no evidence: 1,687 places in unfinished functions, and about 8,000 words of data, most of which no code is seen to reach.
- A wrong name for a right address.
- Faults in the unfinished functions are only listed, because their code differs anyway.
- Behaviour. An audit without faults does not prove that the two programs do the same.

## How progress is counted

- Functions and bytes are always given separately. Percentages are rounded to one decimal place.
- **Matching**, **tested**, **written** and **not written** are separate states and are never added up into one figure for progress.
- Bytes are those of the original's functions without the jump tables behind them, each byte once. The size of our compiled code is never used.
- A byte that two functions share has the lower of their states.
- A few functions have an uncertain end in the original. They are counted as functions, but their bytes are left out. When such a function is matched, its end is known and its bytes join the total, so the total can grow. The size of a function can also be corrected while it is matched. For example, the end of `0x70410` in `src/b/menu.c` turned out to be 40 bytes further on: 3,472,416 became 3,472,456.
- The list of functions can be corrected too. With the fourth update of 2026-12-25 it changed from 10,488 functions to 10,428, because 62 entries were library code, FESL or parts of other functions, and two functions had been missing. Such a step is published apart from new matches, and older figures are not recalculated: [changelog](../CHANGELOG.md). A figure from before that date and one from after it have different bases.
- FESL has a table of its own and is never added to the game's code. Code of the SDK and the C runtime is not counted.

`python tools/progress.py` counts from `config/functions.csv`.

## How a state is accepted

Development happens in a separate working repository. Before a set of changes is accepted there, it is compiled again in full and compared with the original, and it goes through a review that is separate from the work that produced it. The review can refuse a match because of its source, and has done so. The published lists and figures come only from accepted states.

For publication, the accepted state is compiled and compared again with the untouched retail executable, both with the tools in this repository and with a second program that derives every match without sharing code with them. A third compares the initial values of our variables. The program is linked and audited as well.

You can repeat the main part yourself with `python tools/verify.py`.

## What this does not show

- Matching code can have wrong names, types and comments. One case is known and not corrected yet: the names for sets of weapons and sets of characters are probably exchanged. `botSet`, `bots` and `sets` seem to hold weapons, `WeaponSet` and `weaponSets` characters.
- That the program links, passes the audit and has been played for a while does not show that it behaves like the original everywhere. [BUILD_READINESS.md](BUILD_READINESS.md) says what was run.
- The emulator calculates `rsqrtss` and `rcpss` more precisely than the console's processor. Both sides get the same values, so comparisons hold, but the size of a difference can be another one on the console.
