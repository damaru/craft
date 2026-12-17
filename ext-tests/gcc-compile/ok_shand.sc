// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/shand.c
// tags: portable c89
// c-note: the undeclared K&R c parameter takes the default int
// c-note: type; C precedence of >> over & is made explicit.
fn foo(x: i32, c: i32) -> i32 {
    return (x >> 24) & 0xff;
}
fn bar(x: i32) -> i32 {
    return (x & 0xfffff) << 13;
}
