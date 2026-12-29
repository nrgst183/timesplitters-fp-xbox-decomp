# Contributing

You do not need to know the project, or to have decompiled anything before. You do need patience: the easy functions are done.

## Ways to help

| Task | Needs the game and SDK? |
|---|---|
| Better names for functions, fields and globals, with a reason | to check the result, yes |
| Documentation, explanations of a system, corrections | no |
| Checking a guess marked with `(?)` or "guess" in a comment | usually |
| Working out the type and length of a table ([what is missing](docs/BUILD_READINESS.md)) | yes |
| Reviewing a reconstruction that looks wrong | no, but it helps |
| Finishing a function that does not match yet | yes |

## Finding a function to work on

1. Set up the tools: [docs/SETUP.md](docs/SETUP.md).
2. Get the newest state (`git pull`) and open [docs/UNFINISHED.md](docs/UNFINISHED.md). It lists every open function with its file and size.
3. Read the comment above the function in `src/`. It starts with `NONMATCHING` and usually says what still differs.
4. Read [docs/STANDARDS.md](docs/STANDARDS.md) and [docs/MATCHING_GUIDE.md](docs/MATCHING_GUIDE.md) before you try variants.

Good first choices are functions whose comment names a missing piece of logic, and functions in an area whose neighbours you have already read. A function that is "only" two exchanged registers away is often the hardest kind.

Every known function has been written, so the work left is on functions that do not match.

## Avoiding duplicate work

Most development happens in a separate repository and appears here only when a state has been accepted. So a function can be in work, or even finished, without a trace here.

**First search the open issues and pull requests** for the function's address, written like `0x71BE0`.

**No claim is needed** for a small fix that is already finished: one function that matches now, a better name, a corrected comment or type, documentation. Just open the pull request. The risk is only that somebody else solved it at the same time.

**Claim it first** if you are about to put a lot of time into something, such as a large function or a group of them:

- Open an issue with the **Work on a function** template. That is your claim.
- Wait for an answer before you invest much. The maintainer can say whether the function is already in work.
- Claim what you will really work on in the next two weeks, normally one to three functions. If you stop, say so and leave your notes: what you ruled out helps the next person.
- A claim without news for a month is free again.

Notes on a function you did not finish are welcome too, as an issue. Say what you tried and what is left.

## Making the change

- Keep a pull request to one subject: one function, one group of related functions, or one renaming.
- Use the shared headers in `include/`. Do not define a second version of a type, global or prototype that exists there.
- If you define a variable, give it the initial value of the original, and say in the pull request where you read it. `check.py` reports a wrong or missing one when the variable's address is known, see [initial values](docs/VERIFICATION.md#initial-values). A large table of the game's own data should not be added: ask first.
- Changing a shared header can change code in many files. Run the full verification after it.
- Never commit your executable, SDK files, extracted game data, anything from `build/`, disassembly dumps or analysis databases. `.gitignore` covers the usual ones, but look at `git status` yourself.
- Only submit work that is yours to submit. Do not use leaked source code, leaked SDKs or internal documents, and do not submit anything derived from them. Other builds and other games may be consulted for comparison, [under these conditions](docs/REFERENCES.md#other-builds-and-other-games).
- If a name or an idea came from another project, say so and show the evidence in our executable. [docs/REFERENCES.md](docs/REFERENCES.md#citing-outside-work) explains how to cite it.
- Do not edit `docs/UNFINISHED.md`, `config/functions.csv`, `config/matched.csv`, `config/progress.json`, `config/target.json` or the progress table by hand. Maintainers regenerate them when a set of changes has been accepted. `tools/verify.py` reports your new matches as `NEW` until then.

## Checking it

```
python tools/check.py src/b/menu.c        while you work
python tools/verify.py                    before the pull request
```

If the function matches, that is all. If it does not match but you changed its logic, also run the differential test with all three seeds:

```
python tools/difftest.py src/b/menu.c sub_71BE0 --seed 1
python tools/difftest.py src/b/menu.c sub_71BE0 --seed 77
python tools/difftest.py src/b/menu.c sub_71BE0 --seed 5303
```

Report the verdicts as they are. `INCOMPLETE` is not a failure on your side, but it is never a pass either. [docs/VERIFICATION.md](docs/VERIFICATION.md) explains each verdict.

## The pull request

Fill in the template. A reviewer will ask three questions: does it still match everything it matched before, is the evidence what it claims to be, and is this source that a person could have written? A matching function can be turned down for the third reason. That is not about your skill: a form that only serves the match hides what the original looked like.

If you cannot run the full verification, for example because you do not have the SDK, say so in the pull request. Someone else will run it.

**An older starting point is fine.** You do not have to rebase because a new state was published while you were working. The change is tested against the newest state before it is merged. You are asked for help only if the two really conflict.

**The same rules hold for everybody.** Work from the separate repository is held to the same [source standards](docs/STANDARDS.md) as a pull request. If you find source here that breaks them, please report it.

## What happens after that

1. A reviewer checks the change against the newest state with the reference compiler and [SDK](docs/SETUP.md#which-sdk), and reads the source.
2. When it is merged, you stay the author of your commits.
3. `tools/verify.py` reports a new match as `NEW` until the next accepted state. The lists and the progress table are updated then, not in your pull request.
4. The change is brought into the separate repository with you as its author. Updates from there are checked so that they do not overwrite it.

If a pull request is not accepted, you get the reason. A form that matches but is not accepted is still a useful clue, and it can stay open while a better explanation is looked for.

## Reporting a mistake

If our source does something else than the original, open an issue with the **Incorrect reconstruction** template. Say where (address and file), what the original does, what ours does, and how you know: the instructions you read, an input that shows it, or behaviour seen in the game. A clear suspicion is worth reporting too, if you mark it as one. A matching function can still have a wrong name, a wrong type or a misleading comment.

If the original itself does something odd, that is not a mistake to fix. It is kept and listed in [docs/QUIRKS.md](docs/QUIRKS.md).

## Licensing

The project's own work is under the MIT License with a limited scope. Please read [LICENSE.md](LICENSE.md): it does **not** cover the game, the reconstructed game code or the reconstructed FESL library. No license to the underlying third-party material is granted by this project.

By opening a pull request after this section was published, you agree to the following:

- You license **your own original contribution** under the MIT License as scoped in [LICENSE.md](LICENSE.md), to the extent that you have rights in it.
- You are entitled to do so: the work is yours, and no employer or other party has to agree first.
- You keep your copyright. There is nothing to sign, and no rights are transferred.
- You do not claim rights in the original game, and you say so if something in your contribution comes from elsewhere.

For a pull request that was opened earlier, the maintainer asks for this agreement in the pull request before merging it.
