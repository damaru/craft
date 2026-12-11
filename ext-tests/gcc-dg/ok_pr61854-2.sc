// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-2.c
// tags: portable needs-cpp c89 needs-libc
// c-note: dg-do run -std=gnu89; gnu89 enables // comments but the
// c-note: comment does NOT extend past the newline, so the "2" after
// c-note: //**/ is still comment text and the initializer is 1, as in
// c-note: pr61854-1 (c89); the check here is i != 1.
// c-note: __builtin_abort() becomes abort() from stdlib, hand-declared.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var i: c_int = 1;
    var j: c_int = 1;
    if (i != 1 || j != 1) {
        abort();
    }
    return 0;
}
