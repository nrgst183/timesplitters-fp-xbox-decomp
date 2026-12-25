# What is known about the game

Names are ours unless a text in the executable confirms them. The headers in `include/` are the reference for fields and offsets. This page is an overview.

## Main objects

| Object | Where | Size in bytes |
|---|---|---|
| `Player` | `g_players` 0x7B0C48 (pointer), count `g_numPlayers` 0x790950, current one 0x7B0C7C | 5,508 |
| `PlayerView` | `g_views` 0x7B0CE4 (pointer), count 0x7B0CE0, current one 0x7B0CC0 | 4,092 |
| `Chr`, a character | `g_chrs` 0x7356D8 (pointer; 32, or 4 in one mode), active list 0x7A3580 | 3,744 |
| `Prop`, anything placed in a level | `g_props` 0x72F5E8 (pointer), index = id >> 22 | 744 |
| `PlayerSlot`, a profile | 0x7BEDC0, 16 entries | 8,020 |
| HUD and weapon view | 0x7A6160, one for each player | 6,012 |
| Map maker | 0x7844A8 (pointer) | 71,996 |
| Menus | pages 0x6FEBE8, the menu being built 0x7BB1E8, root 0x7613E4 | page 572, line 268 |
| Network client, player, session | 0x774180, 0x777240, 0x774040 | 780, 292, 320 |

## Tables

| Table | Address | Entries |
|---|---|---|
| kinds of character, `ChrType` | 0x53A3C8 | 177 |
| items, `ItemInfo` | 0x4FA128 | 70 |
| game modes, `ModeInfo` | 0x4D1F78 | not settled |
| teams | 0x4D1E38, numbered from 1 | not settled |

## Easily misread

- `Prop.parent` is the `ObjInst` of the carrier, and an `ObjInst` starts with a pointer to its `Prop`.
- The shorts in `PlayerResult` count kills by victim.
- Several functions near 0x1654A0 to 0x16CA00 come from one original file. They share static variables, and all of them are in `src/e/physbody.cpp`.
- The linker merged identical functions. 0x389B0 (does nothing) and 0x35DE70 (returns 0) stand for many different functions of the source.

## Not reliable yet

The total sizes of `ObjInst`, `Bones`, `LevelSetup`, `MapHeader`, `PlacedProp` and `Clock`: only the offsets listed in the headers are supported by matching code.

## Archives

The game's `.pak` archives start with `P5CK`, the offset of the directory and its size. The directory has entries of 16 bytes: CRC-32 of the file name, offset, size, and the packed size, which is 0 for a file that is not packed. `python tools/pak.py list file.pak` lists one.
