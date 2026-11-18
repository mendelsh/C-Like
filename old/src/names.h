#pragma once

// Every name the compiler adds to the C output (helpers, temporary
// variables) starts with this prefix, so it can't collide with names in
// your code: the lexer rejects .c-l names that start with it.
//
// The number was picked once at random. Keep it fixed, so the same .c-l
// file always gives the same C output.
#define CL_PREFIX       "cl_24926735146765970685_"
#define CL_PREFIX_UPPER "CL_24926735146765970685_"
