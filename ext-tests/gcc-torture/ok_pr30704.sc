// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr30704.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the hex float 0x0.fffffffffffff000p-1022 is folded to the
// c-note: decimal literal 2.225073858507201e-308. __DBL_MIN_EXP__
// c-note: == -1021 is folded away (IEEE), leaving only the sizeof
// c-note: check, which keeps its type form. The SIZE_TYPE size is
// c-note: usize. 0x000fedcba9876543LL is composed from 16-bit
// c-note: chunks (E313). memcpy/memcmp are declared in an extern
// c-note: "C" block; taking addresses as ptr void/const ptr void and
// c-note: the union field accesses are in unsafe blocks. The
// c-note: anonymous union in main becomes union uu.
extern "C" {
    fn abort() -> void;
    fn memcpy(dst: ptr void, src: ptr const void, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
union uu { ll: c_longlong, d: f64 }
fn f1() -> c_longlong {
    var t: c_longlong = 0;
    var d: f64 = 2.225073858507201e-308;
    unsafe {
        memcpy((&t) as ptr void, (&d) as ptr const void, sizeof(c_longlong));
    }
    return t;
}
fn f2() -> f64 {
    var t: c_longlong = ((((15 as u64) * (65536 as u64) + (60875 as u64)) * (65536 as u64) + (43463 as u64)) * (65536 as u64) + (25923 as u64)) as c_longlong;
    var d: f64 = 0.0;
    unsafe {
        memcpy((&d) as ptr void, (&t) as ptr const void, sizeof(c_longlong));
    }
    return d;
}
fn main() -> i32 {
    var u: uu = uu { ll: 0 };
    var expectll: c_longlong = ((((15 as u64) * (65536 as u64) + (60875 as u64)) * (65536 as u64) + (43463 as u64)) * (65536 as u64) + (25923 as u64)) as c_longlong;
    if (sizeof(c_longlong) != sizeof(f64)) {
        return 0;
    }
    unsafe {
        u.ll = f1();
        if (u.d != 2.225073858507201e-308) {
            abort();
        }
        u.d = f2();
        if (u.ll != expectll) {
            abort();
        }
    }
    var b: f64 = 234.0;
    var cv: c_longlong = 0;
    var d: f64 = b;
    var e: c_longlong = 0;
    unsafe {
        memcpy((&cv) as ptr void, (&b) as ptr const void, sizeof(f64));
        e = cv;
        if (memcmp((&e) as ptr const void, (&d) as ptr const void, sizeof(f64)) != (0 as c_int)) {
            abort();
        }
    }
    return 0;
}
