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
//                                       struct node { node *next; } works)
//     enum color { ... }; typedef enum color color;        (after: C needs
//                                       the enum's values first)
//     struct node;   ->  also gets the typedef
//
// Valid C stays valid: when the name is already used for something else
// in the file (struct timer timer;  or  typedef int point;) no typedef is
// added.
//
// Only for declarations directly in a file or a block (not a struct
// inside another struct, not in for ( ... )).
//
// Runs after module_renames() (in a module the names are the C names).
void tag_typedefs(cl_file_t *f);
