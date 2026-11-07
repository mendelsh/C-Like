module outer;
import inner;
typedef int t;
int value = 100;
int use(void) {
    int r = 0;
    {
        int value = 1;              // hides outer's value in this block
        r += value;
    }
    r += value;                     // outer's value again: 100
    {
        typedef long t;             // local typedef hides t
        t big = 5;
        r += (int)big;
    }
    t small = 2;                    // module's t again
    return r + small + inner.get() + inner.value;
}
