# Setting up

The compiler and the tools that drive it run on Windows. Nothing here downloads anything that belongs to the game or the SDK: you supply both.

## What you need

| Part | Version | Used for |
|---|---|---|
| Windows | 10 or later | the compiler is a Windows program |
| Python | 3.12 | all tools |
| `default.xbe` | your own copy of the retail game, see below | every comparison |
| Xbox SDK (XDK) | 5849.15, with Visual C++ 7.1, see [Which SDK](#which-sdk) | compiling, linking |
| clang | a recent version | only `tools/analyze.py`, `tools/difftest.py` and the build below, to read declarations. It never decides whether something matches |

The SDK is proprietary and was never sold to the public. This project cannot supply it, link to it or advise you on obtaining it. Without it you can still work on names, documentation and review.

The clang used so far is a 24.0 development build made for Xbox targets. A standard release is expected to work, because the tools only ask it to parse for `i686-pc-windows-msvc`, but this has not been tested.

## Which SDK

**SDK 5849.15, unmodified.** The retail executable names the revisions of this version for five of its libraries, in its header: Direct3D, its graphics helpers, DirectSound, Xbox Live and voice.

**To compare functions** (`check.py`, `verify.py`) the compiler decides: `CL.Exe`, `C1.Dll`, `C1XX.Dll` and `C2.Dll`, version 13.10.3077. These two tools do not check which SDK you have. At the sixth update all 405 object files were the same with the headers of 5849.1 and of 5849.15. A contributor reported that `verify.py` also passed with SDK 5933, on a state from before the network library was in here ([#1](https://github.com/nrgst183/timesplitters-fp-xbox-decomp/issues/1)). The project has not tried that version.

**To build and audit a program** (`link.py`, `linkaudit.py`) the files have to be exactly those of 5849.15. `config/sdk.csv` lists 20 hashes, and `python tools/sdk.py` tells which of yours differ. With any other file `link.py` ends with `INCOMPLETE` and links nothing.

| Part | Version | The same file in 5849.1? |
|---|---|---|
| `CL.Exe`, `C1.Dll`, `C1XX.Dll`, `C2.Dll`, `Link.Exe` in `bin/vc71` | 13.10.3077, linker 7.10.3077 | yes |
| `libc`, `libcmt`, `xapilib`, `xmv`, `xnet`, `xnets`, `xboxkrnl` (`.lib`) | first revision | yes |
| `d3d8`, `dsound`, `xgraphics`, `xonlines`, `xvoice` (`.lib`) | revisions 15, 11, 9, 15 and 4 | **no** |
| all headers in `include`, checked together | | **no:** `xonline.h` and `uix.h` differ |
| `imagebld.exe` and its `cklibver.dll` in `bin` | `imagebld` 1.0.5849.4 | **no** |

So 5849.1 still serves for matching, but `link.py` refuses it.

The hashes come from one copy of the installer. It carries no valid signature, so where that copy comes from is not established. The code of the five libraries is confirmed by the retail executable itself. If a 5849.15 of yours differs from the list, please [report it](../CONTRIBUTING.md#reporting-a-mistake): only the names of the files, not the files.

## The executable

Copy your `default.xbe` to `orig/default.xbe`. It has to be the untouched retail file:

```
SHA-256  3cfd001a84fc3e08175d6c4b2e42ebf49577a089b5d0bd87ac724f61a41816bc
```

`tools/verify.py` compares the contents of all sections with `config/target.json` and stops with `INCOMPLETE` if they differ. The header is not part of that comparison. In PowerShell, `Get-FileHash orig/default.xbe` shows the hash of the whole file.

The folder `orig/` is ignored by Git. Leave it that way.

## Steps

1. Create a virtual environment and install the two packages:

   ```
   python -m venv .venv
   .venv\Scripts\python.exe -m pip install -r requirements.txt
   ```

2. Copy `config/local.example.json` to `config/local.json` and enter your paths. `xdk` is the folder of the SDK that contains `bin/vc71/CL.Exe`, `include` and `lib`. `config/local.json` is ignored by Git.

3. Compare one file:

   ```
   .venv\Scripts\python.exe tools/check.py src/a/playsound.c
   ```

   All 18 functions should be reported as `MATCH`.

4. Check everything. The first run compiles all files, which takes a minute or two. Later runs reuse what has not changed.

   ```
   .venv\Scripts\python.exe tools/verify.py
   ```

   It should end with `passed`.

The rest of the documentation writes `python` for the Python of this environment.

## Building a program

Optional, and for local use only. Matching work does not need it.

```
python tools/sdk.py                          is this the SDK of the project?
python tools/check.py --all                  compile everything
python tools/libcheck.py                     find the SDK functions in the executable
python tools/gendata.py                      make the initial data and compare it with the original
python tools/link.py --fesl-offline --image  link it, and make an executable
python tools/linkaudit.py build/link         compare the result with the retail executable
```

`gendata.py` should report that nothing differs and no word is undecided. `link.py` should report `Link.Exe ended with 0 {}` and `imagebld ended with 0`. `linkaudit.py` takes a few minutes and needs 4 to 6 GB of memory. It should end with `0 problems, 0 incomplete checks`. It also lists differences that are no faults, see [Auditing the linked program](VERIFICATION.md#auditing-the-linked-program). `python tools/test_gendata.py` and `python tools/test_linkaudit.py` check that the two comparisons notice planted errors.

- `check.py --all` ends with exit code 1 because of the functions that do not match. That is normal here.
- The data, the title information, the keys of the certificate and a few small sections come from your own `default.xbe`. Everything is written to `build/link`, which Git ignores. The tools refuse to write outside `build/`. **The result contains data of the game: do not publish it or pass it on.**
- `--fesl-offline` uses `standins/fesl` instead of EA's network library, whose reconstruction is not ready for the normal build. Without it the link fails.
- The result is `build/link/default.xbe`. It takes the place of the original executable beside the game's own files, which you have to supply. It has been run in xemu only, not on a console. This project gives no help with emulators, BIOS files or disc images.
- The memory check: only one audit runs at a time on a computer, and it waits until 8 GB are free. `DECOMP_FREE_GB` sets another number.
- Use a copy of your saves. Exchanging them with the retail game worked in the tests, but the program is not finished.
- [Build readiness](BUILD_READINESS.md) says what has been tested and what has not.

### With the reconstructed network library

```
python tools/link.py --fesl-trial --image --out build/trial
python tools/linkaudit.py build/trial
```

An experiment, for System Link. It links all of `src/fesl` in place of the stand-in. 19 of these functions do not match, and the audit ends with exit code 2, `INCOMPLETE`: it finds no fault, but cannot decide [three places](BUILD_READINESS.md#the-audit-of-the-linked-program). That is neither a pass nor a failure. [Build readiness](BUILD_READINESS.md#system-link) says what has been seen to work.

## When something fails

| Message | Cause |
|---|---|
| `INCOMPLETE: orig/default.xbe or config/local.json is missing` | step 2, or the executable is not in `orig/` |
| `INCOMPLETE: orig/default.xbe is not the untouched retail executable` | another region, another version or a modified file |
| `ERROR` and compiler output | the source does not compile, or `xdk` points to another SDK version |
| `INCOMPLETE: files of the SDK are not those of config/sdk.csv` | see [Which SDK](#which-sdk) |
| `INCOMPLETE: less than 8 GB of memory free`, or another job runs | the audit needs memory, see above |
| `No module named 'capstone'` | the packages of step 1 are not in the Python you are using |
