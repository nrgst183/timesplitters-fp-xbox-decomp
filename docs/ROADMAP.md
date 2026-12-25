# Roadmap

No dates: this is a spare-time project, and the remaining functions are the difficult ones.

## 1. Finish the functions

- Match the functions that are written but differ. [UNFINISHED.md](UNFINISHED.md) lists them.
- Test the behaviour of those that resist, so that "written" becomes at least "tested".
- Write the few that have no source. Most of them are only a few bytes long.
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

FESL 1.4 is EA's network library: 891 functions, 114,094 bytes, from 0x3A9CB0 to 0x3C837C. None of it has source yet. The project has neither source nor a library file for it, so a complete program needs it. `config/functions.csv` lists its functions with the kind `fesl`. The game's own code has priority, so this starts when that is finished. Until then, please choose [functions of the game](UNFINISHED.md).

## 5. Link a program

- Settle the last names that differ between definition and use.
- Link against the SDK libraries and compare the result with the original executable.
- Run reconstructed code in the game for the first time, and test it there.

[BUILD_READINESS.md](BUILD_READINESS.md) lists what is missing. Steps 3 to 5 have hardly begun. Ports, new features and changes to the game are outside the scope of this repository.
