// one file of the folder module shapes: uses names from the others
module shapes;

static double square(double x) { return x * x; }   // private to shapes

double area(t s) {
    switch (s.kind) {
    case CIRCLE: return PI_ISH * square(s.size);
    case SQUARE: return square(s.size);
    }
    return 0;
}

double total(const [t]list *l) {
    double sum = 0;
    for (int i = 0; i < l->count; i++) sum += area(l->items[i]);
    counted += l->count;
    return sum;
}
