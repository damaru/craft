// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-1.c
// tags: portable c99
// c-note: dg-do run with -std=c99 -g3; UCN identifiers in #defines resolved by hand (\u00C0=1, \u00C1=2, \U000000C2=3, wh\u00ff=4, a\u00c4b\u0441\U000003b4e=5) and the abort() checks translated form-for-form; abort declared as a hand-written extern.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    if (1 != 1) {
        abort();
    }
    if (2 != 2) {
        abort();
    }
    if (3 != 3) {
        abort();
    }
    if (4 != 4) {
        abort();
    }
    if (5 != 5) {
        abort();
    }
    return 0;
}
