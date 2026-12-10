# HACL*, vendored

From https://github.com/hacl-star/hacl-star, main branch at commit
f557259007db9933442dde10aa995c1b00bd3446 (2026-10-29; its last tag,
v0.3.0, is from 2020 and has an older layout). Unchanged files from
`dist/msvc-compatible/` (the C every compiler takes: no inline assembly,
no intrinsics, 128-bit integers only through karamel's headers) for:
X25519 (`Hacl_Curve25519_51`), Ed25519 (`Hacl_Ed25519`, and
`Hacl_Hash_SHA2` for its SHA-512), ChaCha20-Poly1305
(`Hacl_AEAD_Chacha20Poly1305`, `Hacl_Chacha20`, `Hacl_MAC_Poly1305`), and
the headers they include (`internal/`, `lib_intrinsics.h`, ...); plus
karamel's headers from `dist/karamel/include/krml/` (as `krml/`) and
`dist/karamel/krmllib/dist/minimal/` (the `FStar_*`, `fstar_uint128_*` and
`LowStar_Endianness.h` here), all from the same commit. Only the files
these need: the list is what `gcc -M` said, plus the 128-bit headers
other compilers take (MSVC: `fstar_uint128_msvc.h`; 32-bit:
`FStar_UInt128_Verified.h`, `fstar_uint128_struct_endianness.h`).

LICENSE.txt: HACL*'s (MIT for this generated C; the karamel headers say
"Apache 2.0 and MIT").

What is proved (HACL*'s README): written in F* (Low*) and proved memory
safe, functionally correct (it computes the specification) and secret
independent (no branch or memory access depends on a secret), then
compiled to this C by KaRaMeL. HACL* is in maintenance mode.

`../hacl.c-l` (c-like's) includes the six .c files; clc compiles with
-I this folder (how their headers include karamel's).
