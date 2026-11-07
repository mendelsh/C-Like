void g(void);
void f(int x) {
    switch (x) {
    case 1:
        defer g();
    case 2:
        break;
    }
}
