// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/call.c
// tags: portable c89 gcc-ext
// c-note: K&R/implicit-int definitions normalised: foo's unspecified
// c-note: parameters become the two i32 arguments it is called with,
// c-note: and main's implicit-int a/b become i32 parameters. foo falls
// c-note: off the end in C; return 0 added. The dg lines are dropped.
fn foo(a: i32, b: i32) -> i32 {
    return 0;
}
fn main(a: i32, b: i32) -> i32 {
    foo(foo(a, b), foo(b, a));
    return 0;
}
