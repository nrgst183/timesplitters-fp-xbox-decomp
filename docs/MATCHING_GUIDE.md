# How to get a match

## Method

1. **Read the original.** `python tools/disasm.py 70410` disassembles a function. Your own analysis tools help, but their output does not belong in this repository.
2. **Get the logic right first.** Compare every constant, call, store and condition. Most "strange compiler behaviour" is a wrong constant, a missing store or a reversed comparison.
3. **Look at the surroundings.** The compiler sees the whole file. A missing neighbour or a wrong file boundary changes code in functions that are themselves correct.
4. **Then try natural variants**, one at a time, from the tables below.
5. **Stop when you only guess.** After about ten forms, write down what differs and what you ruled out, and take another function.

Before you call a difference "only registers", work out which value each register holds on both sides. The compiler assigns the parameters of a `static` function as it likes, so two exchanged arguments can look like a harmless register difference.

## Basics

- The flags are `/O2 /G6 /arch:SSE /Gy /GF /MT`. There is no whole-program optimisation.
- `static` functions may take arguments in registers. Such a function must stand in the same file as all its callers.
- An unused `static` function disappears, so write it together with its caller.
- `__thiscall` functions are C++ methods and need a `.cpp` file. The symbol file needs the decorated name as `check.py` prints it.
- Decompilers often show floats as integers (1077936128 is `3.0f`), invent casts, and show results that do not exist.

## By symptom

| What differs | Try |
|---|---|
| a global is loaded again, other registers around globals | make globals that only this file uses `static`, one at a time |
| a small function is inlined, or is not | the file boundary: a real call to a tiny function suggests that it lived in another file |
| stores to a local array stand one or two instructions too early | the function that receives its address belongs in the same file |
| the order of float loads or of a sum | parentheses around each product, vector components in locals first, an inline helper |
| x87 where the original uses SSE, or the reverse | `float` locals, the type of a stored 0, `sinf` and `cosf` in a `.cpp` file |
| the place of a `return` or a shared ending | one `return` with a result variable against early returns, the test in an inline helper |
| stack slots exchanged | the block in which a local is declared, the order of locals, a structure instead of single locals |
| a loop is unrolled, or is not | `T *p = &a[i]` in the body against `a[i].x`, the type of the counter |
| registers around an array element | no local pointer: write `a[i]` at every use |
| one instruction early or late | a value kept in a local or written out, an unused parameter, a field instead of an offset macro |
| `mov eax,3 / jne / mov eax,21` against `sbb` | `if`/`else` gives the first, `?:` the second |
| several stores of zero | a small `memset`, or a short loop that was unrolled |

## Patterns of this compiler

- `x += 1.0f / a * b` is folded. `dt = 1.0f / a; x += dt * b` is not. Seconds per tick are `x * (1.0f / n)`.
- `a / 72.0f * 32.0f` becomes one constant, `(a / 72.0f) * 32.0f` does not.
- `x *= s` and `x = x * s` can differ. So can `id != p->id` and `p->id != id`.
- `if (event == 1)` gives `cmp`, `switch (event) { case 1: }` gives `dec`.
- `flags & 0x80000000` gives `jns`, `flags < 0` gives `jge`. `!(a <= b)` and `a > b` give different float code.
- A function that ends in a call without `ret` is `__declspec(noreturn)` itself.
- A last call becomes `jmp` only if the arguments are passed on unchanged. An unexpected real call can mean a hidden parameter, such as `__FILE__` and `__LINE__`.
- `return f(x);` ends in `add esp, 4`, a `void` function that calls `f(x);` ends in `pop ecx`.
- Limits are usually `MAX(lo, MIN(x, hi))` with plain macros. The order of the operands matters.
- Vector copies are written by component. Assigning the whole structure adds a `lea`.
- `divSqrt` in `include/cpu.h` stands for an inlined `rsqrtss` that the original has in many places.
- Multi-character constants such as `'NUKE'` are used as tags.
- `/* flags: /GX */` is needed for C++ files whose local objects have destructors.

A pattern found in one function is a hint for others, not a rule. Whether the result is acceptable source is a separate question: [STANDARDS.md](STANDARDS.md).
