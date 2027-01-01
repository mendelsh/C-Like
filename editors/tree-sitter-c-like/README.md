# C-Like's grammar for tree-sitter

What an editor colors `.c-l` files with. `grammar.js` is C's grammar
([tree-sitter-c](https://github.com/tree-sitter/tree-sitter-c), MIT:
`LICENSE`) and what C-Like adds to it. `src/` is made from it, and kept in git
so that nobody needs the tool to use it.

After a change in `grammar.js` (with the `tree-sitter` tool, 0.25, and npm):

```sh
npm install --no-save tree-sitter-c@0.24.1
tree-sitter generate --abi 14
tree-sitter test
```

The grammar reads text as it is written: it doesn't expand macros, and a few
rare forms (`int *[4] p`, a macro that stands for half a statement) are
errors to it. An editor still colors what is around them. Whether a program is
right, `clc` says.
