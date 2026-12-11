// A header in a folder that includes one from the program's folder (found
// by the C compiler's -I; clc looks there too): "body.h", not "../body.h".
#include "body.h"

typedef struct View {
    const Body *body;
} View;
