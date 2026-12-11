#include "ahead.h"

typedef struct Core { float r; } Core;

typedef struct Body {
    int id;
    union {
        float radius;
        const Core *core;
    };
} Body;
