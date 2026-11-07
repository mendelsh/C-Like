[T] T max(T a, T b) { return a > b ? a : b; }
[T] T max3(T a, T b, T c) {
    return [T]max([T]max(a, b), c);
}
