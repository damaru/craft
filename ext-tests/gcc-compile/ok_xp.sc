// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xp.c
// tags: portable c89
// c-note: K&R parameter normalized to a typed i32 fn parameter
// c-note: (implicit int).
fn foo(a: i32) -> i32 {
    return a & 255;
}
