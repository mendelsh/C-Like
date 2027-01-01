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

## Good to know

- A file of a folder module (`shapes/a.c-l` with `#module shapes`) is checked
  with the whole folder. A module's imports are also looked for in the folders
  above it, as the program it is for isn't known.
- C headers: their names have hover and completion, but no definition to go to
  in the system's own headers.
- A generic is checked by the C compiler only where it is used: an error in a
  generic's body that nobody calls isn't shown.
- Each question is answered by a `clc` of its own, so a mistake in your text
  can't stop the server. Its files are in `clc`'s cache folder while it works.
