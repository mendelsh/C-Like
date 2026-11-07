[T] struct list { T *items; int count; };
[T] void put([T]list *l, T x) { l.items[l.count++] = x; }
int main(void) {
    int buf[4];
    [int]list l = { buf, 0 };
    double d = 1.5;
    put(&l, d);
    return 0;
}
