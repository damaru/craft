// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pret-arg.c
// tags: portable c89
// c-note: K&R parameters a..j take the default int type; the
// c-note: implicit int return converts the double result to i32.
fn foo(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32,
    h: i32, i: i32, j: i32, xx: f64) -> i32 {
    return (xx + 1.2345) as i32;
}
