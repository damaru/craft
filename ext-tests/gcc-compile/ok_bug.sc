// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bug.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters; implicit-int
// c-note: parameters and return become i32. The dg -std=gnu89 line is
// c-note: dropped. Parameter b is unused, as in C.
fn foo(a: i32, b: i32) -> i32 {
    return a - 65536;
}
