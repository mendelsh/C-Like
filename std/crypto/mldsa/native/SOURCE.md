# mldsa-native, vendored

From https://github.com/pq-code-package/mldsa-native, tag v2.1.0
(commit c9999d77599a9f0f0281ad745ad59a83f177b22c, 2026-11-26): the
library's `mldsa/` folder (`mldsa_native.c`, `.h`, `_config.h`, `src/`),
unchanged, without the assembly backends (`src/native/`,
`src/fips202/native/`): std/crypto builds the portable C only. LICENSE
is the project's (Apache-2.0 OR ISC OR MIT).

What is proved about this C (the project's README): absence of undefined
behavior (out-of-bounds access, integer overflow) with CBMC. Its results
are checked by test vectors, its constant time by valgrind and its
coding patterns, not by proof. `../mldsa_all.c` (c-like's) sets the
configuration and builds the three parameter sets.

To update: copy the same files from a newer tag, keep the deletions, run
`make test` (std_crypto_mldsa has the project's test vectors).
