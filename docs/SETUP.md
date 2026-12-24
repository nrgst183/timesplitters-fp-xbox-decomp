# Setting up

The compiler and the tools that drive it run on Windows. Nothing here downloads anything that belongs to the game or the SDK: you supply both.

## What you need

| Part | Version | Used for |
|---|---|---|
| Windows | 10 or later | the compiler is a Windows program |
| Python | 3.12 | all tools |
| `default.xbe` | your own copy of the retail game, see below | every comparison |
| Xbox SDK (XDK) | 5849, with Visual C++ 7.1 | compiling, disassembling |
| clang | a recent version | only `tools/analyze.py` and `tools/difftest.py`, to read declarations. It never decides whether something matches |

The SDK is proprietary and was never sold to the public. This project cannot supply it, link to it or advise you on obtaining it. Without it you can still work on names, documentation and review.

The clang used so far is a 24.0 development build made for Xbox targets. A standard release is expected to work, because the tools only ask it to parse for `i686-pc-windows-msvc`, but this has not been tested.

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

## When something fails

| Message | Cause |
|---|---|
| `INCOMPLETE: orig/default.xbe or config/local.json is missing` | step 2, or the executable is not in `orig/` |
| `INCOMPLETE: orig/default.xbe is not the untouched retail executable` | another region, another version or a modified file |
| `ERROR` and compiler output | the source does not compile, or `xdk` points to another SDK version |
| `No module named 'capstone'` | the packages of step 1 are not in the Python you are using |
