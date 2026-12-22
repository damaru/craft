// source: refs/c-testsuite/tests/single-exec/00095.c
// tags: portable c89
// review: ok
// c-note: the three int x declarations collapse to one global; foo returns
// &main as a ptr void
var x: i32 = 3;
fn foo() -> ptr void { unsafe {
    return (&main) as ptr void;
} }
fn main() -> i32 { unsafe {
    if (x != 3) { return 0; }
    x = 0;
    return x;
} }
