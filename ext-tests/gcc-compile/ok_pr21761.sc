// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21761.c
// tags: portable c89
// c-note: uninitialized exponent is zero-initialized. The for loop
// c-note: is sequenced as a while with bit <<= 1 at the tail.
fn f1() -> void {
    var bit: c_long = 0;
    var exponent: c_long = 0;
    exponent = 0 - exponent;
    bit = 1;
    while (exponent != (0 as c_long)) {
        if ((exponent & bit) != (0 as c_long)) {
            exponent = exponent ^ bit;
        }
        bit = bit << (1 as c_long);
    }
}
