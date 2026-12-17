// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/nested-3.c
// tags: portable c89 gcc-ext
// c-note: the GNU nested g is lifted to item level taking its
// c-note: capture t as an explicit pointer parameter (SafeC has
// c-note: no nested functions); the auto prototype and its
// c-note: noinline attribute are dropped. The struct tag a
// c-note: becomes a_s. Field reads through t are inside unsafe.
struct a_s {
    t: i32,
    t1: i32
}
fn g_lifted(t: ptr a_s) -> i32 {
    var r: i32 = 0;
    unsafe {
        r = (*t).t + (*t).t1;
    }
    return r;
}
fn f(i: i32, j: i32) -> i32 {
    var t1: a_s = a_s { t: i, t1: j };
    var t: ptr a_s = (&t1) as ptr a_s;
    return g_lifted(t);
}
