// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr123703.c
// tags: portable c89
// c-note: The bodiless struct S abs(int) prototype becomes an
// c-note: extern "C" fn returning S by value.
struct S {
    a: i32
}
extern "C" {
    fn abs(j: i32) -> S;
}
fn bar(j: i32) -> S {
    return abs(j);
}
