// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr54103-6.c
// tags: portable c89
// c-note: the discarded GNU-ternary statement 0 || 65536*65536 ?:
// c-note: 0 is spelled as a bool-to-i32 sink assignment; SafeC wraps
// c-note: the overflowing product instead of trapping.
fn f() -> void {
    var t: i32 = if ((0 != 0) || ((65536 * 65536) != 0)) { 1 } else { 0 };
}
