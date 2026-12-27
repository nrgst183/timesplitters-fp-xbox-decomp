# Legal notes

**This page describes what the project is and is not. It is not legal advice, and a disclaimer does not settle questions of copyright or licensing.**

- This is an independent, unofficial project for research and preservation. It is not affiliated with, authorised by or endorsed by the developer, the publisher or any rights holder of *TimeSplitters: Future Perfect*, nor by Microsoft.
- Game titles, company names and trademarks belong to their owners and are used only to say what the project is about.
- This repository does not distribute the game, its executable, disc images, textures, models, audio, video or other assets, nor the Xbox SDK, its headers, libraries or compiler.
- You must supply the original materials you need yourself, and you are responsible for having the right to use them where you live.

## What is in the repository

| Material | Nature |
|---|---|
| tools in `tools/`, documentation | original work of the project |
| source in `src/` and `include/` | a reconstruction made by studying the compiled game. The rights in the original program belong to its owners. It includes short texts and constants that the program contains, because the code cannot match without them |
| `src/fesl/`, `include/fesl/` and `include/fesl.h` | a reconstruction of EA's FESL network library, which is part of the game's executable, made in the same way. The rights in it belong to its owners |
| lists in `config/` | addresses, sizes, hashes and names. `config/symbols/xdk.txt` holds names and addresses of SDK functions found in the executable, but none of their code |

## License

The repository has a **scoped** license, [LICENSE.md](../LICENSE.md). It separates these things:

| Material | License |
|---|---|
| **the project's own work**: tools, tests, documentation, its own lists, and original contributions to the source such as comments and explanations | MIT, to the extent that the authors have rights to license |
| **reconstructed game material**: the code in `src/` and `include/` as far as it reproduces or derives from the original program, and texts and constants of the game wherever they appear | **none**. The rights belong to the holders of the rights in the game. No license to the underlying third-party material is granted by this project. |
| **EA's FESL library**: its reconstruction in `src/fesl/` and `include/fesl/`, and the description of its interface | **none**. The rights belong to the owners of the library. No license to the underlying third-party material is granted by this project. |
| **material of other third parties**: names and interfaces of the Xbox SDK, the memory copy routine at `0x245C0`, trademarks | **none** from this project |

What follows from this:

- You may use, change and pass on the tools and the documentation under the terms of the MIT License.
- The license is **no permission to use or distribute the game, the reconstructed game code, the reconstructed FESL library or a program built from them**. It does not say that this is allowed, and the MIT text does not apply to it.
- That a file lies in this repository, or that a function matches the original, does not make it Licensed Material.
- The project does not claim to own the original game, EA's FESL library or any part of them.
- Contributors license only their own original work, see [CONTRIBUTING.md](../CONTRIBUTING.md#licensing).

## Requests of rights holders

If you hold rights in material that you believe should not be here, please open an issue.
