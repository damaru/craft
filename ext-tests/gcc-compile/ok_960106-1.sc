// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960106-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 option dropped. K&R parameter a is implicit
// c-note: i32 and the implicit int return is kept. Bitwise tests become
// c-note: comparisons against 0 for the SafeC logical operators.
fn f(a: i32) -> i32 {
    var r: bool = ((a & 1) != 0) && !(((a & 2) & 4) != 0);
    if (r) {
        return 1;
    }
    return 0;
}
