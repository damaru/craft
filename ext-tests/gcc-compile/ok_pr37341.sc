// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37341.c
// tags: portable c89 gcc-ext
// c-note: __INT_MAX__/sizeof(int) fold to literals. a and b are
// c-note: never written, so they are const. f1 and f4 have no
// c-note: fallthrough return reachable in C; return 0 is added.
const a: c_short = 0;
const b: i32 = 0;
fn f1(x: i32, y: i32) -> i32 {
    if ((x < 0) || (y < 0) || (y >= 32) || (x > (1 >> y))) {
        return x;
    }
    return 0;
}
fn f2(x: i32, y: i32) -> c_uint {
    if ((y <= 0) && (x != 0) && (y < (2147483647 / x))) {
        return x as c_uint;
    }
    return (x * y) as c_uint;
}
fn f3() -> i32 {
    return (182 as c_schar) as i32;
}
fn f4(x: c_uint) -> i32 {
    while (true) {
        if (f2(f3(), f1(a as i32, b)) < x) {
            return 1;
        }
    }
    return 0;
}
