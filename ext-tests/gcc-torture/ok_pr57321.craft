// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57321.c
// tags: portable c89 needs-libc
// c-note: globals a/b/c are renamed ga/gb_g/gc_g and accessed inside
// c-note: unsafe; the boolean &p != c becomes an explicit 0/1 i32.
// c-note: the dead block's local i is renamed iarr. Note the C block
// c-note: is unreachable here (*p is 0, a is 1) so the *b store
// c-note: through the null gb_g never executes, as in C.
var ga: i32 = 1;
var gb_g: ptr i32 = null;
var gc_g: ptr ptr i32 = null;
fn foo(p: ptr i32) -> i32 {
    var pv: i32 = 0;
    var av: i32 = 0;
    unsafe {
        pv = *p;
        av = ga;
    }
    if (pv == av) {
        var iarr: [7][5]ptr i32 = [[null, ..], ..];
        var jarr: [1][1]ptr ptr i32 = [[null, ..]];
        jarr[0][0] = (&iarr[0][0]) as ptr ptr i32;
        var bp: ptr i32 = null;
        var cp: ptr ptr i32 = null;
        unsafe {
            bp = gb_g;
            cp = gc_g;
        }
        var neq: i32 = 0;
        if ((&p) as ptr ptr i32 != cp) {
            neq = 1;
        }
        unsafe {
            *bp = neq;
        }
    }
    return 0;
}
fn main() -> i32 {
    var i: i32 = 0;
    foo((&i) as ptr i32);
    return 0;
}
