// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030405-2.c
// tags: portable c89
// c-note: extern inline becomes a plain fn; fixed becomes a c_long
// c-note: alias; the extern allegro_errno becomes a var global
// c-note: written through inside unsafe; the ternary in ftofix is
// c-note: sequenced through adj.
type fixed = c_long;
var allegro_errno: ptr i32 = null;
fn fixfloor(x: fixed) -> i32 {
    if (x >= (0 as fixed)) {
        return (x >> (16 as fixed)) as i32;
    } else {
        return ((~x) >> (16 as fixed)) as i32;
    }
}
fn fixtoi(x: fixed) -> i32 {
    var part: i32 = ((x & (32768 as fixed)) >> (15 as fixed)) as i32;
    return fixfloor(x) + part;
}
fn ftofix(x: f64) -> fixed {
    if (x > 32767.0) {
        unsafe {
            *allegro_errno = 34;
        }
        return 2147483647 as fixed;
    }
    if (x < -32767.0) {
        unsafe {
            *allegro_errno = 34;
        }
        return -(2147483647 as fixed);
    }
    var adj: f64 = 0.5;
    if (x < 0.0) {
        adj = -0.5;
    }
    return (x * 65536.0 + adj) as fixed;
}
fn fixtof(x: fixed) -> f64 {
    return (x as f64) / 65536.0;
}
fn fixdiv(x: fixed, y: fixed) -> fixed {
    if (y == (0 as fixed)) {
        unsafe {
            *allegro_errno = 34;
        }
        if (x < (0 as fixed)) {
            return -(2147483647 as fixed);
        }
        return 2147483647 as fixed;
    } else {
        return ftofix(fixtof(x) / fixtof(y));
    }
}
fn itofix(x: i32) -> fixed {
    return (x as fixed) << (16 as fixed);
}
fn foo(n: i32) -> i32 {
    return fixtoi(fixdiv(itofix(512), itofix(n)));
}
