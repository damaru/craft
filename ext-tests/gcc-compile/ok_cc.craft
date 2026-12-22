// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cc.c
// tags: portable c89
// c-note: K&R/implicit-int definitions normalised to typed i32
// c-note: parameters and returns (cc6 returns the double value
// c-note: converted to i32, as its implicit int return does in C).
// c-note: cc8's gotos become structured code: a goto L1 falls
// c-note: through L2 (two increments) and goto L2 is one increment,
// c-note: so only a == 0 takes the single-increment path. cc5 writes
// c-note: through p inside unsafe. The dg line is dropped.
fn cc8(a: i32, var b: i32) -> i32 {
    if (a == 0) {
        b += 1;
    } else {
        b += 2;
    }
    return b;
}
fn cc7(a: c_longlong) -> i32 {
    if (a < (0 as c_longlong)) {
        return 1;
    } else {
        return 0;
    }
}
fn cc6(a: f32, var p: f64) -> i32 {
    p = a as f64;
    if (p < 0.0) {
        return p as i32;
    } else {
        return (p + 1.0) as i32;
    }
}
fn cc5(p: ptr c_char, a: c_char) -> i32 {
    unsafe {
        p[2 as usize] = a;
    }
    if ((a as i32) != 0) {
        return 0;
    } else {
        return 1;
    }
}
fn cc4(var a: i32, b: i32, p: ptr i32) -> i32 {
    a = (b as c_short) as i32;
    unsafe {
        *p = a;
    }
    if (a < 0) {
        return 0;
    } else {
        return 1;
    }
}
fn cc1(a: i32, b: i32) -> i32 {
    var x: i32 = 0;
    if (a < b) {
        if ((a as c_uint) < (b as c_uint)) {
            x += 1;
        }
        x += 1;
    }
    return x;
}
fn cc2(a: i32, b: i32) -> i32 {
    var x: i32 = 0;
    if (a <= b) {
        if (a < b) {
            x += 1;
        }
        x += 1;
    }
    return x;
}
fn cc3(var a: i32, b: i32) -> i32 {
    var x: i32 = 0;
    a += b;
    if ((a as c_uint) > (0 as c_uint)) {
        if (a == 0) {
            x += 1;
        }
        x += 1;
    }
    return x;
}
