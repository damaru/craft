// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr108540-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_isinf/__builtin_isnan/__builtin_signbit are
// c-note: rewritten over the f64 bit pattern via a union (the
// c-note: exponent/mantissa/sign-bit tests below);
// c-note: __builtin_strcmp becomes strcmp on str_ptr values.
// c-note: The switch break after the Inf/NaN cases becomes an
// c-note: if/else chain; the union in C is Ubits here.
union Ubits {
    d: f64,
    l: c_longlong,
    ul: c_ulonglong
}
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn str_ptr(s: str) -> ptr const c_char {
    var p: ptr const c_char = null;
    unsafe {
        p = raw_ptr(s) as ptr const c_char;
    }
    return p;
}
fn isinf64(v: f64) -> bool {
    const exp_u: u64 = 0x7ff0000000000000;
    var u: Ubits = Ubits { d: 0.0 };
    var bits: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        u.d = v;
        bits = u.ul;
    }
    const mant_u: u64 = 0x000fffffffffffff;
    return ((bits & (exp_u as c_ulonglong)) == (exp_u as c_ulonglong)) && ((bits & (mant_u as c_ulonglong)) == (0 as c_ulonglong));
}
fn isnan64(v: f64) -> bool {
    return v != v;
}
fn signbit64(v: f64) -> bool {
    const sign_u: u64 = 0x8000000000000000;
    var u: Ubits = Ubits { d: 0.0 };
    var bits: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        u.d = v;
        bits = u.ul;
    }
    return (bits & (sign_u as c_ulonglong)) != (0 as c_ulonglong);
}
fn bar_fn(cp: str, size: usize, sign: c_char, dsgn: i32) -> void {
    if (strcmp(str_ptr(cp), str_ptr("ZERO")) != 0 || size != (4 as usize) || sign != ('-' as c_char) || dsgn != 1) {
        abort();
    }
}
fn foo_fn(x: i32, ch: i32, d_in: f64) -> void {
    var d: f64 = d_in;
    var cp: str = "";
    var size: usize = 0 as usize;
    var sign: c_char = 0 as c_char;
    match (x) {
        42 => {
            if (isinf64(d)) {
                if (d < 0.0) {
                    sign = '-' as c_char;
                }
                cp = "Inf";
                size = 3 as usize;
            } else if (isnan64(d)) {
                cp = "NaN";
                size = 3 as usize;
            } else {
                if (d < 0.0) {
                    d = 0.0 - d;
                    sign = '-' as c_char;
                } else if (d == 0.0 && signbit64(d)) {
                    sign = '-' as c_char;
                } else {
                    sign = 0 as c_char;
                }
                if (ch == ('a' as i32) || ch == ('A' as i32)) {
                    var u: Ubits = Ubits { d: 0.0 };
                    unsafe {
                        u.d = d;
                    }
                    var lv: c_longlong = 0 as c_longlong;
                    unsafe {
                        lv = u.l;
                    }
                    var dsgn: i32 = 0;
                    if (lv < (0 as c_longlong)) {
                        dsgn = 1;
                        const smask_u: u64 = 0x7fffffffffffffff;
                        unsafe {
                            u.l = lv & (smask_u as c_longlong);
                        }
                    } else {
                        dsgn = 0;
                    }
                    if (isinf64(d)) {
                        cp = "INF";
                        size = 3 as usize;
                    } else if (isnan64(d)) {
                        cp = "NAN";
                        size = 3 as usize;
                    } else if (d == 0.0) {
                        cp = "ZERO";
                        size = 4 as usize;
                    } else {
                        cp = "WRONG";
                        size = 5 as usize;
                    }
                    bar_fn(cp, size, sign, dsgn);
                }
            }
        }
        default => {
        }
    }
}
fn main() -> i32 {
    foo_fn(42, 'a' as i32, -0.0);
    return 0;
}
