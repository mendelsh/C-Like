// The new operators: only the tree is checked (no .out file). <<< and
// >>> compile (see rotate.cl); $name needs module types (operators/).

void f(void) {
    x = a <<< 3;                 // rotate left
    x = a + b >>> c;             // + first: (a + b) >>> c
    x = a <<< b == c;            // <<< first: (a <<< b) == c
    x <<<= 2;                    // rotate and assign
    b = b $set 41;               // namespace function as operator
    x = a $set 1 $set 2;         // left to right: (a $set 1) $set 2
    x = a $set b + c;            // same level as +: (a $set b) + c
    x = a * b $set c;            // * first: (a * b) $set c
    x = $lsb b;                  // prefix: like -b
    x = $lsb b $set 3;           // prefix first: ($lsb b) $set 3
}
