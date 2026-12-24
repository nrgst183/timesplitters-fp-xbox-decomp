# Source standards

The aim is source that people can read, and exact matches wherever that is reasonably possible. If you cannot say in a sentence what a form is for, it is not finished.

## Rules

1. **The original decides.** Do not fix, improve or round differently from it. A confirmed oddity stays and gets a row in [QUIRKS.md](QUIRKS.md).
2. **No accepted match may be lost.** `tools/verify.py` checks this.
3. **One definition for each type, one name for each object.** Look in `include/` and `config/symbols/` before you introduce one.
4. **What is uncertain looks uncertain.** Unknown fields are `unkXX`. Guessed meanings are marked as guesses. A name you cannot support is worse than `sub_1C8520`.
5. **A claim needs evidence.** "Matches" comes from `tools/check.py`. "Tested" comes from `tools/difftest.py` with the verdict `SAME` for all three seeds. Everything else is "written".
6. **An incomplete test is not a pass.** A missing file, a crash, a time-out or a reached limit proves nothing, whatever the runs before it showed.
7. **No inline assembly** outside `include/cpu.h`, no byte arrays in place of code, no tricks to force a match.

## What is accepted

| Accepted | Explain it in the pull request | Not accepted, even if it matches |
|---|---|---|
| parentheses that group a calculation as a person would | redundant parentheses that group nothing, `((float)x) + y` | calculations without meaning, `x * 0 + y`, `c ? 0.0f : 0.0f` |
| a local variable whose name says what it holds | an expression in an order nobody would choose | a copy of a parameter or variable that serves only the compiler |
| the order of statements, `if`/`else` against an early `return`, how a loop counts | a form found by an automatic search: say so, and show what it looks like without it | assignments that nothing reads, unless the original really makes them |
| inline functions and macros with a clear purpose, `static`, the type of a variable | `goto`, `__forceinline`, extra compiler flags for a file | conditions that are always true, loops that run once, padding |
| a value written out at each use instead of a local | an array one larger than what is used, an unused parameter: only with evidence from the original | names or comments that hide what a form is for |

When only a form from the last column matches, keep the readable version as `NONMATCHING` and describe the matching form in the comment or the pull request. It is a clue: often a macro, an inline function or a missing local explains it. It does not count as a match, and it does not prove the readable version either.

If the same statement ends both arms of a branch, write it twice only if the original has it at two addresses or if each arm reads as a whole that way.

## Style

- C89 for `.c` files: declarations at the start of a block, because the compiler accepts nothing else, and `/* */` comments, as everywhere in the source.
- Four spaces, opening brace of a function on its own line, other braces on the same line.
- Use `float` constants (`0.5f`) unless the original calculates in `double`.
- Use a field instead of an offset. For a field that a shared type does not have yet, use `FIELD(type, pointer, offset)` from `include/types.h`.
- Comments say what a function does and what is not known. They do not retell the code.

## The comment of an unfinished function

```c
/* the light of a lamp that swings
   NONMATCHING: 4 of 210 instructions: the load of pos.y stands before the call. Constants, calls and stores agree.
   Differential test: SAME with seeds 1, 77 and 5303 */
```

Say what differs, what you compared, and the test verdicts as the tool gave them.
