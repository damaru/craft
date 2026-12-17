// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031203-2.c
// tags: portable c89
// c-note: (&bar)[-1] is spelled as a pointer minus one inside
// c-note: unsafe.
fn foo(bar: i32) -> i32 {
    var rv: i32 = 0;
    unsafe {
        var bp: ptr i32 = (&bar) as ptr i32;
        bp = bp - 1;
        rv = *bp;
    }
    return rv;
}
