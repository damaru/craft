// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53418-1.c
// tags: portable c89
// c-note: the constant ternary (0 ? 1 : 0U / 0) is folded to its
// c-note: selected arm 1; the dead division-by-zero arm is dropped
// c-note: (it is never evaluated in C).
fn f() -> void {
    var i: i32 = 1;
}
