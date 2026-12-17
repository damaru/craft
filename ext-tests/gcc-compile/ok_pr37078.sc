// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37078.c
// tags: portable c89 gcc-ext
// c-note: __builtin_abs is rewritten as a conditional negation; the
// c-note: INT_MIN case wraps in SafeC instead of overflowing. The
// c-note: 0x80000000 comparison is spelled 0-2147483647-1 (E313).
fn foo(b: i32) -> i32 {
    if (b == (0 - 2147483647 - 1)) {
        if (b >= 0) {
            return b;
        }
        return 0 - b;
    }
    return 0;
}
