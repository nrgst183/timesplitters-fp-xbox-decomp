# Roadmap

**Reached:** every known function of the game has been written, and the source links into one program.
No dates: this is a spare-time project, and the remaining functions are the difficult ones.

## 1. Finish the functions

- Match the functions that are written but differ. [UNFINISHED.md](UNFINISHED.md) lists them.
- Test the behaviour of those that resist, so that "written" becomes at least "tested".
- Remove the [known deviations](KNOWN_DEVIATIONS.md).

## 2. Make the source easier to read

- Replace `sub_` and `unk` names where the meaning can be supported.
- Settle types that are still partial.
- Document the systems of the game beyond [SYSTEMS.md](SYSTEMS.md).

This can happen at any time and is a good way in.

## 3. Restore the structure

- Find the boundaries and names of the original source files. Some are named in the executable.
- Give global data definitions, with the right type, size and initial value. Today most of it is only declared.

## 4. Decompile FESL

FESL 1.4 is EA's network library: 895 functions, 114,138 bytes, from 0x3A9CB0 to 0x3C837C. None of it has source yet. The project has neither source nor a library file for it, so a complete program needs it. A local build uses stand-ins that are always offline. `config/functions.csv` lists its functions with the kind `fesl`. The game's own code has priority, so this starts when that is finished. Until then, please choose [functions of the game](UNFINISHED.md).

## 5. From a linked program to a verified one

- Done: link against the SDK libraries, with data from the user's own executable.
- Show that the program runs, and where it behaves differently from the original.
- Settle the last names that differ between definition and use, which the linker is told about today.

[BUILD_READINESS.md](BUILD_READINESS.md) says where this stands. Steps 3 and 4 have hardly begun. Ports, new features and changes to the game are outside the scope of this repository.
