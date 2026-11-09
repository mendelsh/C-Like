module geo;

enum kind { CIRCLE, SQUARE = 5, TRIANGLE };

struct shape {
    kind k;                             // the module's own enum, no "enum"
    int size;
};

int area(const shape *s) {
    switch (s.k) {
    case CIRCLE: return 3 * s.size * s.size;
    case SQUARE: return s.size * s.size;
    default:     return 0;
    }
}

shape make(kind k, int size) {
    shape s = { k, size };
    return s;
}
