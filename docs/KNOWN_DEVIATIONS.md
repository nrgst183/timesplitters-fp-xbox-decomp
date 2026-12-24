# Known deviations

Functions that do not match and are known to calculate something slightly different from the original. All cases come from the order in which floating-point numbers are added or multiplied. For most of them the compiler reorders one copy of an unrolled loop, and no natural source is known that gives the original's order everywhere.

"Runs" are runs on constructed game data, compared bit for bit. How often such cases occur in the game is not known, because nothing here has been tested in the game.

## With ordinary numbers

| Function | What differs | Runs that differ | Can it change a decision? |
|---|---|---|---|
| `0x4C560`, `src/b/geometry.c`: a turned box against a face | the order of two sums | 41 of 1,000, nearly all in the last bit | yes: in 1 of 1,000 a point of contact was 8 cm away |
| `0x4E2F0`, `src/b/geometry.c`: a turned box against glass | the order of two sums | 80 of 1,000, nearly all in the last bit | yes: seen in 1 of 1,400 |
| `0x33B940`, `src/h/mapScript.c`: the nearest node | the order of a sum of squares | 37 of 1,000, constructed so that two nodes are equally far | yes: which of two equally distant nodes is chosen |
| `0x295530`, `src/k/boss81.cpp`: a shield that moves like water | the order of a sum in three of ten loop copies | 40 of 40, by about 1e-7 | no |
| `0x181D40`, `src/e/vehicleMake.c`: the wheels of a vehicle | two of eight wheel radii, last bit | | not known |
| `0x13EB0`, `src/a/fxdraw.c` | last bits | | no, drawing only |

## Only with invalid numbers

If two operands are both NaN, the processor keeps the first one, so exchanged operands store a different NaN. With ordinary numbers these functions showed no difference from this cause:

`0xABF70`, `0xE8490`, `0x101B80`, `0x108780`, `0x10D5E0`, `0x11BCD0`, `0x12BDC0`, `0x175910`, `0x1EEBD0`, `0x1FE500`

## Missing logic

| Function | What is missing |
|---|---|
| `0x70410`, `src/b/menu.c`: the first screens | the publisher's film, chosen by language, is not played (0x705C9 to 0x70606 and 0x70626) |

This list holds what is known. The other functions that are written but not verified may differ in ways nobody has noticed. If you find a case, please [report it](../CONTRIBUTING.md#reporting-a-mistake).
