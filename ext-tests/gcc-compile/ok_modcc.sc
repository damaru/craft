// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/modcc.c
// tags: portable c89
// c-note: K&R definition normalised; the boolean result is cast
// c-note: back to i32 for the implicit-int return.
fn foo(a: i32, b: i32) -> i32 {
    var r: bool = (a % b) == 0;
    return r as i32;
}
