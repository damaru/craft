// source: refs/c-testsuite/tests/single-exec/00037.c
// tags: portable c89
// review: ok
// c-note: &x[1] - &x[0] has no SafeC pointer-difference operator, so the
// distance is computed by walking the pointer one step
fn main() -> i32 { unsafe {
    var x: [2]i32 = [0, 0];
    var p: ptr i32 = null;
    x[1] = 7;
    p = raw_ptr(x);
    p = p + 1;
    if (*p != 7) { return 1; }
    var q: ptr i32 = raw_ptr(x);
    q = q + 1;
    if (q != p) { return 1; }
    return 0;
} }
