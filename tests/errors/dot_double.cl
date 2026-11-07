struct p {
    int x;
};
int main(void) {
    struct p v = { 1 };
    struct p *a = &v;
    struct p **pp = &a;
    return pp.x;
}
