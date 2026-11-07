[T] struct list { T *items; int count; };
[T] void put([T]list *l, T x) { l.items[l.count++] = x; }
int main(void) {
    int i = 0;
    put(&i, 1);
    return 0;
}
