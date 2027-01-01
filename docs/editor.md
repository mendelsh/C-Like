# C-Like in an editor

`clc -lsp` is a language server: an editor starts it, and shows what it says
about `.c-l` files. It speaks the Language Server Protocol (over its input and
output), so any editor that knows the protocol can use it. Nothing else has to
be installed: it is `clc` itself.

What it does:

- **Errors while you type**, also in text that isn't saved: first `clc`'s own
  (after a mistake it reads on, so you see more than one), then, when there are
  none, the types and what the C compiler says.
- **Hover**: a name's type or declaration, and the comment written at it.
- **Go to definition**, also into other modules and `std/`; on an `#import`:
  the module.
- **Find references**: in the program the open file starts (the file and what it
  imports).
- **Completion**: names in scope, a module's names after `list.`, fields and
  functions after `x.`, a struct's fields in `{.`, modules after `#import`.
- **The file's names** (the editor's outline or symbol list).

## Set it up

Tell your editor to start `clc` with `-lsp` for files that end with `.c-l`.
`clc` has to be found: in your `PATH`, or by its full path. It finds `std/` as
it always does (next to `clc`, one folder up, or `CLC_HOME`).

Options that a program needs go with it:
`clc -lsp -I include -DDEBUG=1 -M ../shared`.

## Zed

The extension is in `editors/zed`, not in Zed's own list, so it is installed
from this folder. It needs [Rust](https://rustup.rs) (with `rustup`), and
fetches what else Zed builds it with the first time (about 220 MB).

1. Here: `make && make zed`. It prints a folder, `build/zed`.
2. In Zed, open the command palette (ctrl-shift-p), choose
   `zed: install dev extension` and pick that folder.
3. Open a `.c-l` file: it has colors, and `clc` starts with it.

Zed takes the `clc` in your `PATH`. For another one, or for options, in Zed's
settings (`zed: open settings`):

```json
"lsp": {
  "c-like": {
    "binary": { "path": "/folder/of/c-like/build/clc", "arguments": ["-lsp"] }
  }
}
```

If it doesn't work, `dev: open language server logs` shows what `clc` and Zed
said to each other, and `zed: open log` why an extension didn't build. After a
change in `editors/`: `make zed` again, then "Rebuild" in Zed's list of
extensions. Keep this folder where it is: Zed uses it in place.

## Good to know

- A file of a folder module (`shapes/a.c-l` with `#module shapes`) is checked
  with the whole folder. A module's imports are also looked for in the folders
  above it, as the program it is for isn't known.
- C headers: their names have hover and completion, but no definition to go to
  in the system's own headers.
- A generic is checked by the C compiler only where it is used: an error in a
  generic's body that nobody calls isn't shown.
- Hover and go to definition are answered at once, from a small table the
  server keeps of each open file. It is made when the file is opened and again
  after each edit; in between, the old one answers, and what you just changed
  has no answer. Closing a file frees its table. All tables together take at
  most 32 MB: then the one not used the longest is dropped, and made again when
  it is needed. Another limit, in KB, is `tablesKB` in the editor's
  `initializationOptions`.
- All else (errors, completion, references) is found out by a `clc` of its own,
  so a mistake in your text can't stop the server, and the program it read takes
  no memory afterwards. Its files are in `clc`'s cache folder while it works.
