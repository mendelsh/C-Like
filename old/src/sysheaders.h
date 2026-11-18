#pragma once

#include <stddef.h>

// System headers: #include <stdio.h> and the like.
//
// clc learns their types by asking the C compiler to expand the header
// (cc -E: all of stdio.h's declarations as plain C) and reading that.
// The expanded text is cached per compiler and header in the cache
// folder (see platform.h), together with the list of header files it
// came from: if one of them changes (time or size), it is expanded again.
//
// MSVC is not asked yet (its system types stay unknown).

// The expanded text of system header <name> (e.g. "stdio.h"), new
// memory with its length in *len, or NULL if it can't be had (no
// compiler, no such header, ...).
char *sys_header_text(const char *name, size_t *len);

// Expands and caches the standard C headers (stdio.h, stdlib.h, ...),
// so normal programs never wait. Done once when a compiler is new.
void sys_headers_prefill(void);
