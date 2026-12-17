// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr91450-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; __builtin_mul_overflow into unsigned long
// c-note: long is rewritten by mul_ovf: the exact i64 product (i32
// c-note: operands) truncated to c_ulonglong, overflow iff the
// c-note: product is negative (the only way to leave the unsigned
// c-note: range here).
extern "C" {
    fn abort() -> void;
}
fn mul_ovf(a: i32, b: i32, rp: ptr c_ulonglong) -> i32 {
    var prod: i64 = (a as i64) * (b as i64);
    var ov: i32 = if (prod < 0) { 1 } else { 0 };
    var rp2: ptr c_ulonglong = rp;
    unsafe {
        *rp2 = prod as c_ulonglong;
    }
    return ov;
}

fn foo(a: i32, b: i32) -> c_ulonglong {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) == 0) {
        abort();
    }
    return r;
}
fn bar(a: i32, b: i32) -> c_ulonglong {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (a >= 0) {
        return 0 as c_ulonglong;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) == 0) {
        abort();
    }
    return r;
}
fn baz(a: i32, b: i32) -> c_ulonglong {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (b >= 0) {
        return 0 as c_ulonglong;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) == 0) {
        abort();
    }
    return r;
}
fn qux(a: i32, b: i32) -> c_ulonglong {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (a >= 0) {
        return 0 as c_ulonglong;
    }
    if (b < 0) {
        return 0 as c_ulonglong;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) == 0) {
        abort();
    }
    return r;
}
fn quux(a: i32, b: i32) -> c_ulonglong {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (a < 0) {
        return 0 as c_ulonglong;
    }
    if (b >= 0) {
        return 0 as c_ulonglong;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) == 0) {
        abort();
    }
    return r;
}
fn main() -> i32 {
    if (foo(-4, 2) != ((0 as c_ulonglong) - 8)
        || foo(2, -4) != ((0 as c_ulonglong) - 8)
        || bar(-4, 2) != ((0 as c_ulonglong) - 8)
        || baz(2, -4) != ((0 as c_ulonglong) - 8)
        || qux(-4, 2) != ((0 as c_ulonglong) - 8)
        || quux(2, -4) != ((0 as c_ulonglong) - 8)
        || foo(-2, 1) != ((0 as c_ulonglong) - 2)
        || foo(1, -2) != ((0 as c_ulonglong) - 2)
        || bar(-2, 1) != ((0 as c_ulonglong) - 2)
        || baz(1, -2) != ((0 as c_ulonglong) - 2)
        || qux(-2, 1) != ((0 as c_ulonglong) - 2)
        || quux(1, -2) != ((0 as c_ulonglong) - 2)) {
        abort();
    }
    return 0;
}
