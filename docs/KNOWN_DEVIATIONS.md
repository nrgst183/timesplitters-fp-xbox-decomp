# Known deviations

Functions that do not match and are known to calculate something slightly different from the original. All cases come from the order in which floating-point numbers are added or multiplied. For most of them the compiler reorders one copy of an unrolled loop, and no natural source is known that gives the original's order everywhere.

"Runs" are runs on constructed game data, compared bit for bit. How often such cases occur in the game is hardly known. In an arcade match run beside the original on an emulated processor, `0x4C560` was called 1,356 times and never differed. `0x33B940` and `0x4E2F0` were not entered in those runs.

## With ordinary numbers

| Function | What differs | Runs that differ | Can it change a decision? |
|---|---|---|---|
| `0x4C560`, `src/b/geometry.c`: a turned box against a face | the order of two sums | 41 of 1,000, nearly all in the last bit | yes: in 1 of 1,000 a point of contact was 8 cm away |
| `0x4E2F0`, `src/b/geometry.c`: a turned box against glass | the order of two sums | 80 of 1,000, nearly all in the last bit | yes: seen in 1 of 1,400 |
| `0x33B940`, `src/h/mapScript.c`: the nearest node | the order of a sum of squares | 37 of 1,000, constructed so that two nodes are equally far | yes: which of two equally distant nodes is chosen |

### Two constructed cases with one contact more

In two constructed cases the original finds four points of contact and our source finds five. Each was made from a test record by moving the centre of the box up or down. At the next smaller number both programs agree again.

| Function | Height of the box's centre | Original | Ours |
|---|---:|---:|---:|
| `0x4C560` | 184.66342163085938 | 4 | 5 |
| `0x4E2F0` | 13.808448791503906 | 4 | 5 |

Both cases were measured before the source of these functions last changed in the fourteenth update, and were not run again. The 1,000 runs above were, with the same results. Whether such a position occurs in the game is not known.

## Only with invalid numbers

If two operands are both NaN, the processor keeps the first one, so exchanged operands store a different NaN. With ordinary numbers these functions showed no difference from this cause:

`0x777E0`, `0xC66F0`, `0xE8490`, `0x108780`, `0x10D5E0`, `0x1EEBD0`, `0x251450`

## In the FESL library

Five functions of `src/fesl` that do not match gave other results than the original in tests with made-up input: `0x3B07D0`, `0x3B1BF0`, `0x3B7EA0`, `0x3BF000`, `0x3C4A40`. The first and the last of them ran in the [System Link tests](BUILD_READINESS.md#system-link). In the matches that passed they had no visible effect. Of the other 14, one gave the same results, and for 13 the tests decided nothing.

This list holds what is known. The other functions that are written but not verified may differ in ways nobody has noticed. If you find a case, please [report it](../CONTRIBUTING.md#reporting-a-mistake).
