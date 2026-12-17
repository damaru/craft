// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030313-1.c
// tags: portable c89 needs-libc
// c-note: static inline dropped; switch becomes match; pointer field reads,
// c-note: global x borrow and all pointer work are inside unsafe; a[b++] is
// c-note: sequenced as a[b] = ...; b += 1.
struct A {
    p: c_ulong,
    q: c_ulong,
    r: c_ulong,
    s: c_ulong,
}
var x: A = A { p: 13, q: 14, r: 15, s: 16 };
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn bar() -> ptr A {
    unsafe {
        var r: ptr A = null;
        match (8) {
            2 => {
                abort();
            }
            8 => {
                r = (&x) as ptr A;
            }
            default => {
                abort();
            }
        }
        return r;
    }
}
fn foo(x: ptr c_ulong, y: i32) -> void {
    unsafe {
        if (y != 12) {
            abort();
        }
        if (x[0] != 1 || x[1] != 11) {
            abort();
        }
        if (x[2] != 2 || x[3] != 12) {
            abort();
        }
        if (x[4] != 3 || x[5] != 13) {
            abort();
        }
        if (x[6] != 4 || x[7] != 14) {
            abort();
        }
        if (x[8] != 5 || x[9] != 15) {
            abort();
        }
        if (x[10] != 6 || x[11] != 16) {
            abort();
        }
    }
}
fn main() -> i32 {
    unsafe {
        var a: [40]c_ulong = [0, ..];
        var b: i32 = 0;
        var t: ptr A = null;
        a[b] = 1;
        b += 1;
        a[b] = 11;
        b += 1;
        a[b] = 2;
        b += 1;
        a[b] = 12;
        b += 1;
        a[b] = 3;
        b += 1;
        t = bar();
        a[b] = (*t).p;
        b += 1;
        a[b] = 4;
        b += 1;
        t = bar();
        a[b] = (*t).q;
        b += 1;
        a[b] = 5;
        b += 1;
        t = bar();
        a[b] = (*t).r;
        b += 1;
        a[b] = 6;
        b += 1;
        t = bar();
        a[b] = (*t).s;
        b += 1;
        foo((&a[0]) as ptr c_ulong, b);
        exit(0);
        return 0;
    }
}
