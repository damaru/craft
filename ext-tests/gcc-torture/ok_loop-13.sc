// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-13.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #define TYPE long becomes c_long; the TYPE * parameters are
// c-note: copied to local pointers (ptr parameter bindings are
// c-note: immutable, E003) and dereferenced/indexed inside unsafe; the
// c-note: array argument is passed as (&x[0]) as ptr c_long.
extern "C" {
    fn abort() -> void;
}
fn scale(alpha: ptr c_long, x: ptr c_long, n: i32) -> void {
    var ap: ptr c_long = alpha;
    var xp: ptr c_long = x;
    var av: c_long = 0 as c_long;
    unsafe {
        av = *ap;
    }
    if (av != (1 as c_long)) {
        for (var i: i32 = 0; i < n; i += 1) {
            var ix: i32 = i * 2;
            var tmpr: c_long = 0 as c_long;
            var tmpi: c_long = 0 as c_long;
            unsafe {
                tmpr = *ap * xp[ix];
                tmpi = *ap * xp[ix + 1];
                xp[ix] = tmpr;
                xp[ix + 1] = tmpi;
            }
        }
    }
}
fn main() -> i32 {
    var x: [10]c_long = [0, ..];
    var alpha: c_long = 2 as c_long;
    for (var i: i32 = 0; i < 10; i += 1) {
        x[i] = i as c_long;
    }
    var xp: ptr c_long = null;
    var ap: ptr c_long = null;
    unsafe {
        xp = (&x[0]) as ptr c_long;
        ap = (&alpha) as ptr c_long;
    }
    scale(ap, xp, 5);
    if (x[9] != (18 as c_long)) {
        abort();
    }
    return 0;
}
