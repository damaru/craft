// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr91450-2.c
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

fn foo(a: i32, b: i32) -> void {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) != 0) {
        abort();
    }
    if (r != (0 as c_ulonglong)) {
        abort();
    }
}
fn bar(a: i32, b: i32) -> void {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (a >= 0) {
        return;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) != 0) {
        abort();
    }
    if (r != (0 as c_ulonglong)) {
        abort();
    }
}
fn baz(a: i32, b: i32) -> void {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (b >= 0) {
        return;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) != 0) {
        abort();
    }
    if (r != (0 as c_ulonglong)) {
        abort();
    }
}
fn qux(a: i32, b: i32) -> void {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (a >= 0) {
        return;
    }
    if (b < 0) {
        return;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) != 0) {
        abort();
    }
    if (r != (0 as c_ulonglong)) {
        abort();
    }
}
fn quux(a: i32, b: i32) -> void {
    var r: c_ulonglong = 0 as c_ulonglong;
    if (a < 0) {
        return;
    }
    if (b >= 0) {
        return;
    }
    if (mul_ovf(a, b, (&r) as ptr c_ulonglong) != 0) {
        abort();
    }
    if (r != (0 as c_ulonglong)) {
        abort();
    }
}
fn main() -> i32 {
    foo(-4, 0);
    foo(0, -4);
    foo(0, 0);
    bar(-4, 0);
    baz(0, -4);
    qux(-4, 0);
    quux(0, -4);
    return 0;
}
