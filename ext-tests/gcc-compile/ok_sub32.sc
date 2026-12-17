// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sub32.c
// tags: portable c89
// c-note: dg option line dropped. K&R foo(a) is normalized to
// c-note: a typed i32 parameter and return (implicit int).
fn foo(a: i32) -> i32 {
    return a + 32;
}