// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-1-utf8.c
// tags: portable c99
// c-note: dg-do run with -std=c99 -g3; UTF-8 identifiers in #defines resolved by hand (À=1, Á=2, Â=3, whÿ=4, aÄbсδe=5) and the abort() checks translated form-for-form; abort declared as a hand-written extern.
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
