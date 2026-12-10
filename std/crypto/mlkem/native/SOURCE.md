# mlkem-native, vendored

From https://github.com/pq-code-package/mlkem-native, tag v2.1.0
(commit 4d69d6b0358e678e3a694ea1bb8404a41770f68e, 2026-11-26): the
library's `mlkem/` folder (`mlkem_native.c`, `.h`, `_config.h`, `src/`),
unchanged, without the assembly backends (`src/native/`,
`src/fips202/native/`): std/crypto builds the portable C only. LICENSE
is the project's (Apache-2.0 OR ISC OR MIT).

What is proved about this C (the project's SOUNDNESS.md): memory and type
safety (no out-of-bounds access, no integer overflow) with CBMC. Its
results are checked by test vectors and its constant time by valgrind,
not by proof. `../mlkem_all.c` (c-like's) sets the configuration and
builds the three parameter sets.

To update: copy the same files from a newer tag, keep the deletions, run
`make test` (std_crypto_mlkem has the project's test vectors).
