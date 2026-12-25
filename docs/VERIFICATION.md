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

- `check.py` compares every variable that has an initial value in our source and a known address in the original, from its first byte to the next symbol. A difference is reported as `DATA`.
- **It does not compare variables without an initial value in our source.** They start with 0, and if the original starts with something else, nothing says so. When you define a variable, look at its bytes in the original.
- For each published state, all definitions with a known address are compared by a separate program, including those without a value. That program is not in this repository yet.
- Variables that are only declared are not compared at all. [Build readiness](BUILD_READINESS.md) says how many there are.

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

## How progress is counted

- Functions and bytes are always given separately. Percentages are rounded to one decimal place.
- **Matching**, **tested**, **written** and **not written** are separate states and are never added up into one figure for progress.
- Bytes are those of the original's functions without the jump tables behind them, each byte once. The size of our compiled code is never used.
- A byte that two functions share has the lower of their states.
- A few functions have an uncertain end in the original. They are counted as functions, but their bytes are left out. When such a function is matched, its end is known and its bytes join the total, so the total can grow. The size of a function can also be corrected while it is matched. The last time, the end of `0x70410` in `src/b/menu.c` turned out to be 40 bytes further on: 3,472,416 became 3,472,456.
- FESL has a table of its own and is never added to the game's code. Code of the SDK and the C runtime is not counted.

`python tools/progress.py` counts from `config/functions.csv`.

## How a state is accepted

Development happens in a separate working repository. Before a set of changes is accepted there, it is compiled again in full and compared with the original, and it goes through a review that is separate from the work that produced it. The review can refuse a match because of its source, and has done so. The published lists and figures come only from accepted states.

For publication, the accepted state is compiled and compared again with the untouched retail executable, both with the tools in this repository and with a second program that derives every match without sharing code with them. A third compares the initial values of our variables.

You can repeat the main part yourself with `python tools/verify.py`.

## What this does not show

- Matching code can have wrong names, types and comments. One case is known and not corrected yet: the names for sets of weapons and sets of characters are probably exchanged. `botSet`, `bots` and `sets` seem to hold weapons, `WeaponSet` and `weaponSets` characters.
- Data that is only declared is not verified, and nothing has been linked. See [BUILD_READINESS.md](BUILD_READINESS.md).
- No reconstructed code has run in the game or on a console.
- The emulator calculates `rsqrtss` and `rcpss` more precisely than the console's processor. Both sides get the same values, so comparisons hold, but the size of a difference can be another one on the console.
