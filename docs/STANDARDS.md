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

Commercial source contains unused variables, calculations without a use and remnants of features that were removed. The compiler drops them, but they can still decide a register or the order of two instructions. Such a form may be a value that nobody reads, a start value, a second name for something, or a test or loop that was dropped.

**What `FORM UNCERTAIN` means.** The function compiles to exactly the bytes of the original, so it counts as a match. What is not known is how the original source was written at some place. Several ways of writing it may give the same bytes, or the form rests on evidence that does not settle it. The label is no statement about the behaviour of the function, and it does not mean that the match is half finished. The comment says which part is shown, which is a guess, and what else gives the same bytes. The label goes when better evidence or a plainer text that matches is found.

A form that leaves no instruction is accepted when **all** of these hold:

1. **It is specific.** The match depends on this value or operation, not on how many variables, parentheses or statements there are. Show it with a few controls: the same kind of thing with another value, and names that are used, must not match as well.
2. **It leaves a trace in the original,** at an address you can name: a register, a place on the stack, an order, a load that nobody uses, the head of a loop. "It matches" is not the trace.
3. **It is plausible.** You can say in one sentence why a programmer would have written it, best with a similar place in the game, and without mentioning the compiler.
4. **No plainer form is known that matches.**
5. **It contradicts nothing and is safe:** no side effects, no read out of bounds, of memory that was not set, or through a pointer that may be null there.
6. **It is marked.** The comment starts with `FORM UNCERTAIN` and says what the original shows, what is a guess, and which other forms give the same bytes.

When several plausible expressions cannot be told apart, evidence for the operation is enough. Write the plainest one and name the others.

- A plain copy, of the same type and with the same value, also needs a role that its first name does not have.
- Some forms are never accepted, and others need more evidence: [below](#unusual-forms-uneven-use-and-counting).
- Such a match counts. It stays open for a better text: a plainer form that matches replaces it, and whoever found the first one keeps the credit.

### Unusual forms, uneven use and counting

These rules hold for work submitted since 2026-12-30. Earlier decisions stay as they are. They ask nothing more of a form that nobody would have questioned if it had been written first. For the forms they name, they go before the six points above.

**Never accepted,** unless the maintainer decides otherwise for a single function:

- filler, in any number. Parentheses that group nothing and only move a count are filler;
- calculations without meaning;
- a question whose answer is plain to the reader;
- names or comments that hide what a form is for;
- invented code that is said to have been left out of the original.

**Unusual forms** are refused at first, even if every byte matches. These are a branch that only repeats another, a choice whose branches are all equal, a second name for a value, a start value nobody reads, and a block without a reason. One can be accepted when **all** of these hold:

1. Every byte matches, and the review has compiled it again.
2. The original gives evidence. Either this function has a trace at an address you can name, and the form explains it. Or the same habit stands at two separate places in matching functions, and no plainer text that was tried removes the difference here.
3. You can say in one sentence what the programmer meant, without mentioning the compiler. "An oversight" alone is not enough.
4. The plainer versions you know were tried and do not match.
5. A control of the same weight but with another meaning does not match. None is needed if the trace is an instruction of the original that no count can bring about.
6. The comment says what is shown, what is a guess, and which other forms give the same bytes.

If the control matches as well, the maintainer decides, provided there is evidence under point 2. Without it, the form is refused. The maintainer also confirms each of the first five forms accepted in this way.

**Uneven use** means that a macro, a helper or a way of writing stands at some places of its kind and not at others. First compile the consistent versions. If none of them matches, uneven use can be accepted when:

- the places differ in meaning, and you wrote down that difference and its reason **before** you had the match. Or the original itself uses different kinds of instruction there, such as another sign or width, and not only another order;
- the macro, helper or way of writing stands in a matching function, or the original shows it;
- you did not draw another line after the first one had failed;
- the comment says that the use is uneven and that the consistent version does not match.

A form that is both unusual and uneven needs the evidence for both.

**Found by counting.** If you found a form by trying how many variables, parentheses or statements it takes, say so. That counts neither for it nor against it. One notation kept up for everything of a kind, such as a pair of parentheses round every product, is allowed in this way. Without a match, a form whose only reason is the count does not go into the source.

Whatever is accepted under these rules is marked `FORM UNCERTAIN`.

### Two kinds of special acceptance

**Single decisions.** The matches in this table do **not** meet the rules. The maintainer accepted each one by name, for that function only. None is a precedent, the rules stay as they are, and a plainer text that matches replaces them.

| Function | What the rules would refuse | History and reason |
|---|---|---|
| `0x9DEB0` | a field cleared twice, without a reason one could name (point 3); accepted against the advice of the review | text found by JizzyRivers. Accepted with the seventh update |
| `0x5ADC0`, `0x750F0` | a second name that is a plain copy without a known role | matched before, and listed here since the eighth update |
| `0x24CF60` | one field written in two ways | accepted with the eighth update |
| `0x25FB70`, `0x1F2380` | a branch that holds only the copy of a statement | accepted with the eighth update |
| `0x31A130` | two equal branches | accepted with the eighth update |
| `0x18EA90` | a start value nobody reads | First refused, because setting another pointer to 0 gives the same bytes. A further control then did not match, and the original has two places where pointers are set to 0 and set again unread (`0x60061`, `0x6F700`). The review recommended it with its doubts, and the maintainer accepted it |
| `0x10EE10` | a macro used at two of four places | First refused as uneven. The maintainer accepted it because the difference in meaning had been written down before the match, `0x10D070` supports it, and inconsistent writing is plausible in the original. It is not ruled out that the number of brackets alone decides |
| `0x2E0500` | three equal branches | Refused three times. The original loads the value they ask about and never uses it. The maintainer reopened it on new supporting evidence: two other matches, one with equal branches (`0x19A130`) and one with such an unused load (`0x22A3B0`). What stood in the branches is a guess |
| `0xBCB00` | one position reached in two ways | First refused. The review later withdrew its main objection: each consistent version gives only one of two details of the original, and `0x176360` has a similar mixture. The maintainer then accepted it |
| `0x363D90` | a branch that only repeats another | Listed as refused in the eighth update. A published PS2 demo of the same game, about three months older, has three separate stores at this place (`0x4D34CC`, `0x4D351C`, `0x4D3524` there). The Xbox version has one (`0x364494`), so that its source still had three is inferred. An earlier control spoke against the third branch. It did not match, was not repeated, and stays unresolved |
| `0xD73B0` | five branches that can never run | First accepted, then withdrawn by the maintainer, because the evidence came only from *Second Sight*, another game. Then the PS2 demo of this game was found to have the same six branches (`0x1D7E48` there). Five of them could not run there either. The Xbox version shows that there was more than one branch, but two give the same bytes. That all six were still there is inferred. The function stays open for a better text |

**Accepted under the rule for unusual forms.** These **meet** its conditions. They are listed because the maintainer confirms the first five.

| Function | Form | Evidence |
|---|---|---|
| `0xE4EA0` | a vector is cleared whole, and two of its parts are set again before anything reads them | the same habit in our matching source of `0x85CC0`, `0x22E7E0` and `0x1D8C90`. It was not checked whether their bytes show it. A control of the same weight does not match. The original shows only the third part being cleared |
| `0x219CA0` | the body stands in a loop over a list with one entry | the PS2 demo has that loop (`0x360CCC` to `0x360D28` there), and our matching source of `0xD7780` and `0xDAC30` has the same habit. A pointer, an index without the loop, and a loop that does not use its index do not match. The Xbox version shows no loop, so that it was still there is inferred |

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
