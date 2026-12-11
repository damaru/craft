// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/builtin-macro-1.c
// tags: portable c99 needs-cpp needs-libc
// c-note: dg-do run (PR preprocessor/64803); the test ensures __LINE__
// c-note: expands to the constant line of the macro expansion point inside
// c-note: a function-like macro: M(a with __LINE__ on the following line)
// c-note: defines int L19 = 19 and asserts L19 == __LINE__ (19), and main
// c-note: asserts L19 == 19 again. SafeC has no preprocessor and no
// c-note: __LINE__ token, so #define C/L/M, the ## pasting and #include
// c-note: <assert.h> are resolved by hand: the pinned value 19 becomes an
// c-note: item-level var L19, and assert(L19 == 19) becomes an explicit
// c-note: if-check calling abort() (C assert has no SafeC spelling here).
// c-note: The C file's #define L(x) C(L, x) paste L##19 yields the name
// c-note: L19, kept verbatim.
extern "C" {
    fn abort() -> void;
}
var L19: i32 = 19;
fn main() -> i32 {
    if (L19 != 19) {
        abort();
    }
    return 0;
}
