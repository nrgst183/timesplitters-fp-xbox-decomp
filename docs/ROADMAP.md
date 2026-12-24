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
- Give global data definitions. Today most of it is only declared.

## 4. Link a program

- Settle names that differ between definition and use, and functions defined in more than one place.
- Link against the SDK libraries and compare the result with the original executable.
- Run reconstructed code in the game for the first time, and test it there.

Steps 3 and 4 have hardly begun. Ports, new features and changes to the game are outside the scope of this repository.
