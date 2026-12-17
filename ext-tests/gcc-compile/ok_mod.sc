// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mod.c
// tags: portable c89
// c-note: K&R definition normalised; both parameters and the
// c-note: return are implicit int.
fn foo(a: i32, b: i32) -> i32 {
    return a % b;
}
