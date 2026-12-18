# stb_truetype, vendored

- From: https://github.com/nothings/stb (Sean Barrett and contributors). License: MIT or public
  domain (Unlicense), the user's choice (`LICENSE`, copied from the end of the header).
- Release: `stb_truetype.h - v1.26` (the last release), 5,079 lines, sha256
  `ecd30b05e0dd4fea3a13c26810dd9e1992dc379049482c393d5a19e6b5090aab`. Taken from a copy already on
  the machine where it was added (the same bytes in three projects there); compare with upstream's
  `stb_truetype.h` at the release before relying on it.
- Taken, unchanged: `stb_truetype.h`.
- Ours: `impl.c`: `#define STB_TRUETYPE_IMPLEMENTATION` and the header again (its code, in
  std/truetype's unit only; a module's own `#define` would get a module prefix).
- Its own warning, kept in std/truetype's: it checks little in a font file. A file made to break
  it can read and write out of bounds: use fonts the program ships, not ones from strangers.
- Updating: take the new `stb_truetype.h`, change the version and hash above, run
  `make test T="std_truetype std_gfx_face"`.
