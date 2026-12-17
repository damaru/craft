// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cmul.c
// tags: portable c89
// c-note: K&R definition normalised; implicit-int parameter and
// c-note: return become i32. The dg line is dropped.
fn foo(a: i32) -> i32 {
    return a * 84;
}
