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
| the order of statements, `if`/`else` against an early `return`, how a loop counts | a form found by an automatic search: say so, and show what it looks like without it | assignments that nothing reads, unless there is evidence that the original made them: [below](#forms-that-leave-no-instruction) |
| inline functions and macros with a clear purpose, `static`, the type of a variable | `goto`, `__forceinline`, extra compiler flags for a file | conditions that are always true, loops that run once, padding |
| a value written out at each use instead of a local | an array one larger than what is used, an unused parameter: only with evidence from the original | names or comments that hide what a form is for |

When only a form from the last column matches, keep the readable version as `NONMATCHING` and describe the matching form in the comment or the pull request. It is a clue: often a macro, an inline function or a missing local explains it. It does not count as a match, and it does not prove the readable version either.

If the same statement ends both arms of a branch, write it twice only if the original has it at two addresses or if each arm reads as a whole that way.

## Forms that leave no instruction

Commercial source contains unused variables, calculations without a use and remnants of features that were removed. The compiler drops them, but they can still decide a register or the order of two instructions. Such a form may be a value that nobody reads, a start value, a second name for something, or a test or loop that was dropped. It is accepted when **all** of these hold:

1. **It is specific.** The match depends on this value or operation, not on how many variables, parentheses or statements there are. Show it with a few controls: the same kind of thing with another value, and names that are used, must not match as well.
2. **It leaves a trace in the original,** at an address you can name: a register, a place on the stack, an order, a load that nobody uses, the head of a loop. "It matches" is not the trace.
3. **It is plausible.** You can say in one sentence why a programmer would have written it, best with a similar place in the game, and without mentioning the compiler.
4. **No plainer form is known that matches.**
5. **It contradicts nothing and is safe:** no side effects, no read out of bounds, of memory that was not set, or through a pointer that may be null there.
6. **It is marked.** The comment starts with `FORM UNCERTAIN` and says what the original shows, what is a guess, and which other forms give the same bytes.

When several plausible expressions cannot be told apart, evidence for the operation is enough. Write the plainest one and name the others.

- A plain copy, of the same type and with the same value, also needs a role that its first name does not have.
- Still refused, even if it matches: whatever only moves a count, arithmetic without meaning, tuned parentheses, conditions that are always true, one thing written in two ways, a branch that holds only the copy of a statement, and equal branches whose contents are not shown.
- Such a match counts. It stays open for a better text: a plainer form that matches replaces it, and whoever found the first one keeps the credit.

**Exceptions.** Seven matches do not meet these rules. The maintainer accepted each of them by name. None is a precedent, the rules stay as they are, and a plainer text that matches replaces them.

| Function | What the rules would refuse |
|---|---|
| `0x9DEB0` | a field cleared twice, without a reason one could name (point 3); accepted against the advice of the review |
| `0x5ADC0`, `0x750F0` | a second name that is a plain copy without a known role |
| `0x24CF60` | one field written in two ways |
| `0x25FB70`, `0x1F2380` | a branch that holds only the copy of a statement |
| `0x31A130` | two equal branches |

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
