void g(void);
void f(int x) {
    if (x) defer g();
}
