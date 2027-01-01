# Other people's code in C-Like

C-Like is under the MIT license ([LICENSE](LICENSE)). Some modules of `std/`
hold or follow other people's work, each under its own license. All of them
allow any use, also in closed and paid programs.

**Shipping a program?** Its binary holds the parts of `std/` it uses. Put
C-Like's `LICENSE` with it, and the texts below for the modules it imports,
also through another module (a file of credits, or a page in the program, is
enough). A module that isn't in the list needs only C-Like's own.

| module | from | license | its text |
|---|---|---|---|
| `hash` (also through `map`, `stable_map`) | [rapidhash](https://github.com/Nicoshev/rapidhash), Nicolas De Carli, based on Wang Yi's wyhash | MIT | the top of `std/hash.c-l` |
| `thread` (its `Semaphore`, `Pool`, `Blocks`; also through `gpu`, `gfx`, `ui`), `vec` (some of its arithmetic), `simd`, `simd8`, `ids`, `slab`, `lifo`, `frame` | [Box3D](https://github.com/erincatto/box3d), Erin Catto | MIT | `std/physics/rigid/LICENSE` |
| `physics/space`, `physics/collision`, `physics/rigid` | Box3D | MIT | `std/physics/rigid/LICENSE` |
| `crypto/x25519`, `crypto/ed25519`, `crypto/aead`, `crypto/hacl` | [HACL*](https://github.com/hacl-star/hacl-star), INRIA, CMU, Microsoft | MIT | `std/crypto/hacl/native/LICENSE.txt` |
| `crypto/mlkem` | [mlkem-native](https://github.com/pq-code-package/mlkem-native) | MIT, ISC or Apache 2.0, as you choose | `std/crypto/mlkem/native/LICENSE` |
| `crypto/mldsa` | [mldsa-native](https://github.com/pq-code-package/mldsa-native) | MIT, ISC or Apache 2.0, as you choose | `std/crypto/mldsa/native/LICENSE` |
| `gfx/post` | AMD's FSR 1; Timothy Lottes' FXAA | MIT; BSD | `std/gfx/LICENSES.txt` |
| `gfx/pbr` | the AgX and Khronos Neutral tone maps | MIT; Apache 2.0 | `std/gfx/LICENSES.txt` |

These ask for nothing:

| module | from | license |
|---|---|---|
| `audio` | [miniaudio](https://github.com/mackron/miniaudio), David Reid | public domain (or MIT No Attribution) |
| `truetype`, `gfx/font`, `ui` (the fonts) | [stb_truetype](https://github.com/nothings/stb), Sean Barrett | public domain (or MIT) |
| `random` | xoshiro256** and splitmix64, David Blackman and Sebastiano Vigna | public domain (CC0) |
| `gfx/pbr` (its ACES tone map) | Krzysztof Narkowicz's fit | public domain (CC0) |
| `gfx/pbr` (`env_brdf`) | Brian Karis' fit, [Physically Based Shading on Mobile](https://www.unrealengine.com/en-US/blog/physically-based-shading-on-mobile) | free to use, no credit needed (Epic Games) |

Only for the tests, in no program: the Liberation Sans font (`tests/fonts/`,
SIL Open Font License) and the test vectors of mlkem-native and mldsa-native.

Only for editors, in no program: `editors/tree-sitter-c-like` is made from
[tree-sitter-c](https://github.com/tree-sitter/tree-sitter-c), Max Brunsfeld and
others (MIT, its `LICENSE` there).
