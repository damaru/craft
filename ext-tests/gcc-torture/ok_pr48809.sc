// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr48809.c
// tags: portable c89 needs-libc
// c-note: switch becomes match on the shifted value x + 2 so the
// c-note: negative case (-62) has a nonnegative pattern (SafeC
// c-note: negative patterns trigger spurious unreachable warnings);
// c-note: each arm value is offset accordingly in the pattern only.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_schar) -> i32 {
    var y: i32 = 0;
    var xv: i32 = (x as i32) + 2;
    match (xv) {
        2 => { y = 1; }
        3 => { y = 7; }
        4 => { y = 2; }
        5 => { y = 19; }
        6 => { y = 5; }
        7 => { y = 17; }
        8 => { y = 31; }
        9 => { y = 8; }
        10 => { y = 28; }
        11 => { y = 16; }
        12 => { y = 31; }
        13 => { y = 12; }
        14 => { y = 15; }
        15 => { y = 111; }
        16 => { y = 17; }
        17 => { y = 10; }
        18 => { y = 31; }
        19 => { y = 7; }
        20 => { y = 2; }
        21 => { y = 19; }
        22 => { y = 5; }
        23 => { y = 107; }
        24 => { y = 31; }
        25 => { y = 8; }
        26 => { y = 28; }
        27 => { y = 106; }
        28 => { y = 31; }
        29 => { y = 102; }
        30 => { y = 105; }
        31 => { y = 111; }
        32 => { y = 17; }
        33 => { y = 10; }
        100 => { y = 18; }
        0 => { y = 19; }
        default => { y = 0; }
    }
    return y;
}
fn main() -> i32 {
    if (foo(98 as c_schar) != 18) {
        abort();
    }
    if (foo(97 as c_schar) != 0) {
        abort();
    }
    if (foo(99 as c_schar) != 0) {
        abort();
    }
    if (foo((0 - 62) as c_schar) != 19) {
        abort();
    }
    if (foo((0 - 63) as c_schar) != 0) {
        abort();
    }
    if (foo((0 - 61) as c_schar) != 0) {
        abort();
    }
    if (foo(28 as c_schar) != 105) {
        abort();
    }
    if (foo(27 as c_schar) != 102) {
        abort();
    }
    if (foo(29 as c_schar) != 111) {
        abort();
    }
    return 0;
}
