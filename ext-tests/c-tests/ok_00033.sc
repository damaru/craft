// source: refs/c-testsuite/tests/single-exec/00033.c
// tags: portable c89
// review: ok
var g: i32 = 0;
fn effect() -> i32 { unsafe {
    g = 1;
    return 1;
} }
fn main() -> i32 { unsafe {
    var x: i32 = 0;
    g = 0;
    x = 0;
    if (x != 0 && effect() != 0) { return 1; }
    if (g != 0) { return 2; }
    x = 1;
    if (x != 0 && effect() != 0) {
        if (g != 1) { return 3; }
    } else {
        return 4;
    }
    g = 0;
    x = 1;
    if (x != 0 || effect() != 0) {
        if (g != 0) { return 5; }
    } else {
        return 6;
    }
    x = 0;
    if (x != 0 || effect() != 0) {
        if (g != 1) { return 7; }
    } else {
        return 8;
    }
    return 0;
} }
