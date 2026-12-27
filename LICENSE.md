# License

**This license covers the project's own work. It does not cover the game.** Read the scope first: the MIT License below applies only to what is called Licensed Material here.

## 1. Licensed Material

"Licensed Material" means the original work of the authors of this repository, to the extent that they hold rights in it and are able to license it:

- the tools in `tools/`;
- the testing infrastructure, `tests/` and the test procedures;
- the documentation: `README.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, the files in `docs/`, and the templates in `.github/`;
- the project's own configuration and lists in `config/`, as far as any rights exist in them;
- the original contributions to `src/`, `include/` and `standins/`, such as comments, explanations and other original expression that does not come from the game or from a third party.

"The Software" in the MIT License below means the Licensed Material and nothing else.

## 2. What is not licensed

**No permission is given for the following, and none is implied**, whether it appears in a file of its own or within a file named above:

- **The game.** *TimeSplitters: Future Perfect*, its program code, data, texts, characters, audio, artwork and other content.
- **Reconstructed game material.** The code in `src/` and `include/` is a reconstruction made by studying the compiled game. As far as it reproduces or is derived from protected expression of the original program, the rights belong to the holders of the rights in the game. The authors of this repository do not own those rights and cannot license them. The same holds for such passages in `tests/`, `standins/`, `config/` and the documentation, for example short texts and constants of the game.
- **EA's FESL library.** The code in `src/fesl/` and `include/fesl/` is a reconstruction of EA's network library, made by studying the compiled game. The rights in that library belong to its owners. What is said above about reconstructed game material holds for it in the same way.
- **Third-party material.** The Xbox SDK and its names and interfaces, the description of the interface of FESL in `include/fesl.h`, and the memory copy routine at `0x245C0`, which has the form of a routine published by AMD (`src/a/copy.c` and `asmCopyBlocks` in `include/cpu.h`, see [docs/REFERENCES.md](docs/REFERENCES.md#what-outside-work-has-contributed)).
- **Trademarks** and names of games, companies and products.
- **Anything a build takes from your own files.** A program made with these tools contains data of the game and code of the Xbox SDK. This license gives no right to distribute it.

If it is unclear whether something is Licensed Material, do not assume that it is.

## 3. No statement about ownership

The authors do not claim to own the original game, EA's FESL library or any part of them. This license is no statement that using, copying or distributing the reconstructed game material or the reconstructed library is permitted. Whoever uses it has to judge that for themselves. Much of this repository was written with AI tools, as the [README](README.md#how-this-was-made) says. Whether and how far rights exist in such work can differ from country to country. The license covers whatever rights the authors do have, and claims no others.

## 4. The MIT License, for the Licensed Material

Copyright (c) 2026 nrgst183 and the contributors to this repository

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
