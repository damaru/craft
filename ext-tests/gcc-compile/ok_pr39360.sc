// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39360.c
// tags: portable c89
// c-note: the static local c[2] in bar is spelled directly as
// c-note: (&a[0]) inside unsafe (c[1] held a). foo falls off the end
// c-note: in C; a return 0 is added.
var a: [1]i32 = [1];
fn bar(x: ptr ptr i32) -> void {
    unsafe {
        *x = (&a[0]) as ptr i32;
    }
}
fn foo(x: ptr ptr i32) -> i32 {
    bar(x);
    return 0;
}
