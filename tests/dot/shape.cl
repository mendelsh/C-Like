module shape;

typedef struct {
    int w, h;
} t;

int area(const t *s) {
    return s.w * s.h;                   // s is a pointer: s->w * s->h
}
