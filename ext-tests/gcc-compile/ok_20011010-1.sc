// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011010-1.c
// tags: portable c89 gcc-ext
// c-note: the GNU statement expression in the for increment is
// c-note: sequenced after the body: while (1) { if (used()) return 0; }.
// The uninitialised counter i is zero-initialised.
extern "C" {
    fn used() -> i32;
}
fn foo() -> i32 {
    var i: i32 = 0;
    while (used() != 0) {
        i += 1;
        while (true) {
            if (used() != 0) {
                return 0;
            }
        }
    }
    return i;
}
