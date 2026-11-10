#pragma once

#include "load.h"

// struct / union / enum names are usable without the word struct:
//
//     struct point { int x, y; };   ->  point p;   works too
//
// In C this is a typedef with the same name, written next to the
// definition:
//
//     typedef struct point point; struct point { ... };    (before: so
//                                       struct node { node *next; } works;
//                                       at the top level of a file it goes
//                                       in f->tag_forward, written before
//                                       all types, see order.h)
//     enum color { ... }; typedef enum color color;        (after: C needs
//                                       the enum's values first)
//     struct node;   ->  also gets the typedef
//
// Valid C stays valid: when the name is already used for something else
// in the file (struct timer timer;  or  typedef int point;) no typedef is
// added.
//
// For declarations in a file or a block, also a struct defined inside
// another struct (struct outer { struct inner { ... } in; }: in C, inner
// is a name for the whole file too). Not in for ( ... ).
//
// Runs after module_renames() (in a module the names are the C names).
void tag_typedefs(cl_file_t *f);

// static { ... } blocks: each function and variable inside gets "static"
// in C (types can't be static in C; they are only private to a module).
// The "static {" and "}" lines become comments. Generic versions from a
// block are made static by emit.c. Runs before tag_typedefs().
void static_blocks(cl_file_t *f);
