// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr47538.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped; field accesses
// c-note: through xp/yp (local copies of the pointer parameters)
// c-note: and ptr indexing are inside unsafe; c_ulong loop indexes
// c-note: are cast to usize for ptr indexing; __builtin_memcpy
// c-note: becomes cinclude memcpy with sizeof(d) spelled 32.
use cs = cinclude("string.h");
struct S { a: f64, b: f64, c: ptr f64, d: c_ulong }
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr S, y: ptr S) -> void {
    var xp: ptr S = x;
    var yp: ptr S = y;
    unsafe {
        var n: c_ulong = (*yp).d + 1 as c_ulong;
        var m: f64 = 0.25 * ((*yp).b - (*yp).a);
        (*xp).a = (*yp).a;
        (*xp).b = (*yp).b;
        var xc: ptr f64 = (*xp).c;
        var yc: ptr f64 = (*yp).c;
        if (n == 1 as c_ulong) {
            xc[0] = 0.0;
        } else if (n == 2 as c_ulong) {
            xc[1] = m * yc[0];
            xc[0] = 2.0 * xc[1];
        } else {
            var o: f64 = 0.0;
            var p: f64 = 1.0;
            for (var i: c_ulong = 1; i <= n - 2 as c_ulong; i += 1) {
                xc[i as usize] = m * (yc[(i - 1 as c_ulong) as usize] - yc[(i + 1 as c_ulong) as usize]) / (i as f64);
                o += p * xc[i as usize];
                p = -p;
            }
            xc[(n - 1 as c_ulong) as usize] = m * yc[(n - 2 as c_ulong) as usize] / ((n as f64) - 1.0);
            o += p * xc[(n - 1 as c_ulong) as usize];
            xc[0] = 2.0 * o;
        }
    }
}
fn main() -> i32 {
    var x: S = S { a: 0.0, b: 0.0, c: null, d: 0 };
    var y: S = S { a: 0.0, b: 0.0, c: null, d: 0 };
    var carr: [4]f64 = [10.0, 20.0, 30.0, 40.0];
    var darr: [4]f64 = [0.0, ..];
    var earr: [4]f64 = [118.0, 118.0, 118.0, 118.0];
    y.a = 10.0;
    y.b = 6.0;
    y.c = (&carr[0]) as ptr f64;
    x.c = (&darr[0]) as ptr f64;
    y.d = 3;
    unsafe {
        cs.memcpy((&darr[0]) as ptr void, (&earr[0]) as ptr const void, 32 as usize);
    }
    foo((&x) as ptr S, (&y) as ptr S);
    if (darr[0] != 0.0) {
        abort();
    }
    if (darr[1] != 20.0) {
        abort();
    }
    if (darr[2] != 10.0) {
        abort();
    }
    if (darr[3] != -10.0) {
        abort();
    }
    y.d = 2;
    unsafe {
        cs.memcpy((&darr[0]) as ptr void, (&earr[0]) as ptr const void, 32 as usize);
    }
    foo((&x) as ptr S, (&y) as ptr S);
    if (darr[0] != 60.0) {
        abort();
    }
    if (darr[1] != 20.0) {
        abort();
    }
    if (darr[2] != -10.0) {
        abort();
    }
    if (darr[3] != 118.0) {
        abort();
    }
    y.d = 1;
    unsafe {
        cs.memcpy((&darr[0]) as ptr void, (&earr[0]) as ptr const void, 32 as usize);
    }
    foo((&x) as ptr S, (&y) as ptr S);
    if (darr[0] != -20.0) {
        abort();
    }
    if (darr[1] != -10.0) {
        abort();
    }
    if (darr[2] != 118.0) {
        abort();
    }
    if (darr[3] != 118.0) {
        abort();
    }
    y.d = 0;
    unsafe {
        cs.memcpy((&darr[0]) as ptr void, (&earr[0]) as ptr const void, 32 as usize);
    }
    foo((&x) as ptr S, (&y) as ptr S);
    if (darr[0] != 0.0) {
        abort();
    }
    if (darr[1] != 118.0) {
        abort();
    }
    if (darr[2] != 118.0) {
        abort();
    }
    if (darr[3] != 118.0) {
        abort();
    }
    return 0;
}
