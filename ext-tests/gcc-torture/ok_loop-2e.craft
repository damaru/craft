// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-2e.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the sizeof branches are resolved by hand for this LP64
// c-note: target (sizeof(usize) == sizeof(c_long)), so start is
// c-note: __LONG_MAX__ (built in a u64 local, then cast to usize);
// c-note: start &= -32 is rewritten as clearing the low 5 bits via %;
// c-note: the C local named start is renamed maddr (start is reserved);
// c-note: *q++ = &p[i] is pointer arithmetic on local copies inside
// c-note: unsafe, and the int-to-pointer cast of start is in unsafe.
extern "C" {
    fn abort() -> void;
}
fn f(p: ptr i32, q: ptr ptr i32) -> void {
    var pp: ptr i32 = p;
    var qp: ptr ptr i32 = q;
    var tp: ptr i32 = null;
    for (var i: i32 = 0; i < 40; i += 1) {
        unsafe {
            tp = pp + (i as usize);
            *qp = tp;
            qp = qp + 1;
        }
    }
}
fn main() -> i32 {
    var q: [40]ptr i32 = [null, ..];
    var start_u: u64 = 9223372036854775807;
    var maddr: usize = start_u as usize;
    maddr = maddr - (maddr % (32 as usize));
    var pv: ptr void = null;
    var pi: ptr i32 = null;
    var pq: ptr ptr i32 = null;
    var expect: ptr i32 = null;
    var got: ptr i32 = null;
    unsafe {
        pv = maddr as ptr void;
        pi = pv as ptr i32;
        pq = (&q[0]) as ptr ptr i32;
        q[39] = null;
        expect = pi + (39 as usize);
    }
    f(pi, pq);
    unsafe {
        got = q[39];
    }
    if (got != expect) {
        abort();
    }
    return 0;
}
