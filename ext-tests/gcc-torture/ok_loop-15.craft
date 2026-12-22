// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-15.c
// tags: portable c89 needs-libc
// c-note: the unsigned long * parameters are copied to locals (ptr
// c-note: parameter bindings are immutable, E003); *end-- = *temp-- is
// c-note: sequenced as load, store, then decrements inside unsafe; the
// c-note: pointer ordering end > start is evaluated inside unsafe; the
// c-note: int loop counters start/end are renamed si/ei.
extern "C" {
    fn abort() -> void;
}
fn foo(startp: ptr c_ulong, endp: ptr c_ulong) -> void {
    var e: ptr c_ulong = endp;
    var s: ptr c_ulong = startp;
    var t: ptr c_ulong = null;
    unsafe {
        t = e - 1;
    }
    while (true) {
        var gt: bool = false;
        unsafe {
            gt = e > s;
        }
        if (!gt) {
            break;
        }
        unsafe {
            *e = *t;
            e = e - 1;
            t = t - 1;
        }
    }
}
fn main() -> i32 {
    var a: [5]c_ulong = [0, ..];
    for (var si: i32 = 0; si < 5; si += 1) {
        for (var ei: i32 = 0; ei < 5; ei += 1) {
            for (var k: i32 = 0; k < 5; k += 1) {
                a[k] = k as c_ulong;
            }
            var ps: ptr c_ulong = null;
            var pe: ptr c_ulong = null;
            unsafe {
                ps = (&a[si]) as ptr c_ulong;
                pe = (&a[ei]) as ptr c_ulong;
            }
            foo(ps, pe);
            for (var k2: i32 = 0; k2 <= si; k2 += 1) {
                if (a[k2] != (k2 as c_ulong)) {
                    abort();
                }
            }
            for (var k3: i32 = si + 1; k3 <= ei; k3 += 1) {
                if (a[k3] != ((k3 - 1) as c_ulong)) {
                    abort();
                }
            }
            for (var k4: i32 = ei + 1; k4 < 5; k4 += 1) {
                if (a[k4] != (k4 as c_ulong)) {
                    abort();
                }
            }
        }
    }
    return 0;
}
