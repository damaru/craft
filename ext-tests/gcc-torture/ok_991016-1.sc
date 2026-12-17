// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991016-1.c
// tags: portable c89 needs-libc
// c-note: T0/T1/T2 become i32/c_long/c_longlong directly; the void*
// c-note: argument is reinterpreted with unsafe casts; do-while with the
// c-note: --n value used is sequenced as body, decrement, break on zero;
// c-note: n is a var copy of the immutable parameter.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn doit(sel: i32, n0: i32, p: ptr void) -> i32 {
    var n: i32 = n0;
    match (sel) {
        0 => {
            var p0: ptr i32 = null;
            unsafe {
                p0 = p as ptr i32;
                while (true) {
                    *p0 = *p0 + *p0;
                    n -= 1;
                    if (n == 0) {
                        break;
                    }
                }
                return (*p0 == 0) as i32;
            }
        }
        1 => {
            var p1: ptr c_long = null;
            unsafe {
                p1 = p as ptr c_long;
                while (true) {
                    *p1 = *p1 + *p1;
                    n -= 1;
                    if (n == 0) {
                        break;
                    }
                }
                return (*p1 == 0) as i32;
            }
        }
        2 => {
            var p2: ptr c_longlong = null;
            unsafe {
                p2 = p as ptr c_longlong;
                while (true) {
                    *p2 = *p2 + *p2;
                    n -= 1;
                    if (n == 0) {
                        break;
                    }
                }
                return (*p2 == 0) as i32;
            }
        }
        default => {
            abort();
        }
    }
    return 0;
}
fn main() -> i32 {
    var v0: i32 = 1;
    var v1: c_long = 1;
    var v2: c_longlong = 1;
    var vp: ptr void = null;
    unsafe {
        vp = (&v0) as ptr void;
    }
    doit(0, 5, vp);
    unsafe {
        vp = (&v1) as ptr void;
    }
    doit(1, 5, vp);
    unsafe {
        vp = (&v2) as ptr void;
    }
    doit(2, 5, vp);
    if (v0 != 32) {
        abort();
    }
    if (v1 != 32) {
        abort();
    }
    if (v2 != 32) {
        abort();
    }
    exit(0);
    return 0;
}
