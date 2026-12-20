// source: refs/c-testsuite/tests/single-exec/00040.c
// tags: portable c89 needs-libc
// review: ok
// c-note: calloc(64, sizeof(int)) becomes a zero-filled [64]i32 global; go's
// x and y are mutable params (var); the C & of two comparisons is written
// && since SafeC & is not defined for bool (the operands are 0/1 either way)
extern "C" {
    type FILE;
}
var N: i32 = 0;
var t: [64]i32 = [0, ..];
fn chk(x: i32, y: i32) -> i32 { unsafe {
    var i: i32 = 0;
    var r: i32 = 0;
    r = 0;
    i = 0;
    while (i < 8) {
        r = r + t[x + 8 * i];
        r = r + t[i + 8 * y];
        if ((x + i < 8) && (y + i < 8)) { r = r + t[x + i + 8 * (y + i)]; }
        if ((x + i < 8) && (y - i >= 0)) { r = r + t[x + i + 8 * (y - i)]; }
        if ((x - i >= 0) && (y + i < 8)) { r = r + t[x - i + 8 * (y + i)]; }
        if ((x - i >= 0) && (y - i >= 0)) { r = r + t[x - i + 8 * (y - i)]; }
        i += 1;
    }
    return r;
} }
fn go(n: i32, var x: i32, var y: i32) -> i32 { unsafe {
    if (n == 8) {
        N += 1;
        return 0;
    }
    while (y < 8) {
        while (x < 8) {
            if (chk(x, y) == 0) {
                t[x + 8 * y] += 1;
                go(n + 1, x, y);
                t[x + 8 * y] -= 1;
            }
            x += 1;
        }
        x = 0;
        y += 1;
    }
    return 0;
} }
fn main() -> i32 { unsafe {
    go(0, 0, 0);
    if (N != 92) { return 1; }
    return 0;
} }
