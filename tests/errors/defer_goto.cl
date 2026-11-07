void g(void);
void f(void) {
    defer g();
    goto end;
end:
    ;
}
