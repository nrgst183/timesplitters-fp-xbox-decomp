# Build readiness

How far the project is from a program that behaves like the original. State of 2026-12-25, fourth update.

**It links. Whether it runs is not verified for this state.** All source files link into one program, together with data from your own executable and stand-ins for the FESL library. [SETUP.md](SETUP.md#building-a-program) has the commands. This page is separate from the matching figures on purpose: the two answer different questions and are never combined.

## What has been shown

Repeated from a clean checkout of this repository, with its own tools:

| Step | Result |
|---|---|
| all source files compile | yes |
| the game's initial data, made from the user's executable and laid out at the original addresses | equal to the original, 0 bytes differ |
| pointers in that data | 8,927, all written as names that the linker resolves. No word is undecided |
| errors planted in the data: a wrong byte, wrong pointers, a missing one | all noticed |
| Microsoft's linker with `--fesl-offline` | ends with 0, no errors, no warnings, nothing forced |
| the SDK's tool that makes an `.xbe` | ends with 0 |
| the same link without the FESL stand-ins | fails, as it should: 78 names of FESL have no owner |

**Not shown:** that the program starts, that it plays, or that it behaves like the original. A link only proves that every name has an owner. The program is also not identical to the retail executable, and is not meant to be: code and data lie at other addresses, and some functions do not match.

**Known fault: the wrong C runtime.** `tools/link.py` links the multithreaded runtime (`libcmt`) and leaves out the single-threaded one (`libc`). The retail executable uses the single-threaded one: 32 object files whose code differs between the two occur in it only in their `libc` form, among them `realloc`, `rand` and `strtok`, and none only in its `libcmt` form. Its header names both libraries. So the linked program differs from retail here in a way that can matter when it runs. The matching figures are not affected, because functions are compared one by one and without the linker. This is to be corrected with a later state.

## Matching is not building

| Question | What answers it |
|---|---|
| Is our code the original's code? | matching: 10,200 of 10,428 functions, 88.5% of the bytes |
| Does code that does not match behave the same? | tests: 17 functions passed. For 210 others it is not established |
| Can it be linked? | this page: yes |
| Does it run like the original? | nothing yet, for this state |

A function that does not match can still be linked, so the missing matches are not what stands in the way. The other way round, a matching function says nothing about the data it uses: its bytes are the same whether a variable starts with the right value or not.

## Code

| | |
|---|---|
| Functions of the game with source | 10,427 of 10,428, 3,471,948 of 3,471,996 bytes |
| Without source of its own | one, `0x32830`, 48 bytes |
| Functions and variables used under a name that differs from the one in their definition | 10. `link.py` tells the linker which belong together, by their address |

`0x32830` is a loop over constructors that the compiler produces by itself. It comes out of our source with the original's bytes, so nothing is left to write. It is only not on the list of matches yet.

The total was 10,488 functions before. The [changelog](../CHANGELOG.md) explains the change.

## Global data

Most variables are only declared in the source, not defined: about 3,500 variables have no definition in any file. A build takes their contents from the user's own executable, with `tools/gendata.py`. The tool and this repository hold no values: types come from the declarations, names from `config/symbols`, and `config/data_pointers.csv` says in 72 entries why a word is a pointer or a number.

That makes a link possible, but it does not reconstruct the data. The following table is about the source, as counted for the previous state.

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
- The tables hold thousands of pointers to functions and to other data. `gendata.py` writes them as names, because the addresses change when anything moves.

How the game's own tables should be handled in the source is undecided. Extracted data does not belong in this repository, see [LEGAL.md](LEGAL.md).

### Initial values

All definitions in our source that have a known address were compared with the original: 1,032 definitions at 978 addresses, 1,169,335 bytes, most of them zero. All are the same. `tools/check.py` now makes this comparison as well, also for variables without an initial value. See [VERIFICATION.md](VERIFICATION.md#initial-values).

## Libraries

- **SDK and C runtime.** Our source calls about 300 functions of eight SDK libraries. They come from the SDK, which everybody has to supply. The retail executable was linked with later fixes of five of them than the SDK 5849 examined here has. At most 74 library functions differ, one of which our source calls directly (`D3DDevice_Swap`). A working program should be possible with either, an identical one is not.
- **FESL.** Our source needs 78 names of EA's network library. The library has 895 functions, and neither source nor a library file for it exists here. `standins/fesl` takes its place in a local build and always answers "no connection". It was written from what our source does with the answers. In a few places, each marked with an address, it gives the answer that the original library gives. It is not a reconstruction, is compared with nothing and counts for nothing. FESL itself is planned as a later step, see the [roadmap](ROADMAP.md#4-decompile-fesl).

## What is still open

| Open point | Effect |
|---|---|
| the C runtime | the link takes `libcmt`, retail has `libc` |
| whether the program starts and plays | not verified for this state |
| behaviour of 210 functions that do not match | uncertain. A few are [known to differ slightly](KNOWN_DEVIATIONS.md) |
| code that relies on what lies behind an object in memory | the generated data keeps the original distances. Not fully known for data that our source defines |
| SDK libraries older than those in the retail executable | small differences are possible |
| FESL | no online services |
| the game's tables as source | not reconstructed, taken from the user's executable |
