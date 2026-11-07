module generic_receiver_inside;
import glist;
[T] void twice([T]glist.t *l, T x) {
    l.push(x);
}
