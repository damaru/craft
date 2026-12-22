// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-6.c
// tags: portable needs-cpp c89 needs-libc
// c-note: dg-do run -std=gnu89; hand-resolved #if: the "#if 0" branch
// c-note: (a // comment line) is dropped and the "#else" branch taken.
// c-note: In gnu89 the // comment "*/" ends at the newline, so "+1"
// c-note: is NOT commented out: i = 0 + 1 = 1 (the check is i != 1).
// c-note: __builtin_abort() becomes abort().
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var i: c_int = 0 + 1;
    if (i != 1) {
        abort();
    }
    return 0;
}
