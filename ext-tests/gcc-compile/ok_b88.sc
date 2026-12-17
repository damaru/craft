// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/b88.c
// tags: portable c89
// c-note: the double parameter is a var parameter (it is negated).
// c-note: main falls off the end in C; return 0 added.
fn foo(var d: f64) -> i32 {
    d = 0.0 - d;
    if (d < 0.0) {
        return 1;
    }
    return 2;
}
fn main() -> i32 {
    foo(0.0);
    return 0;
}
