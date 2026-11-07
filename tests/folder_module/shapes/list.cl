module shapes;

[T] struct list { T items[8]; int count; };

[T] void push([T]list *l, T x) { l->items[l->count++] = x; }

static {
    int counted = 0;            // shared by the module's files
}

int how_many(void) { return counted; }
