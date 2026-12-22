// source: refs/c-testsuite/tests/single-exec/00041.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var n: i32 = 0;
    var t: i32 = 0;
    var c: i32 = 0;
    var p: i32 = 0;
    c = 0;
    n = 2;
    while (n < 5000) {
        t = 2;
        p = 1;
        while (t * t <= n) {
            if (n % t == 0) { p = 0; }
            t += 1;
        }
        n += 1;
        if (p != 0) { c += 1; }
    }
    if (c != 669) { return 1; }
    return 0;
}
