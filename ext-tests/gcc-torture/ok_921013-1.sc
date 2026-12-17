// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921013-1.c
// tags: portable c89 needs-libc
// c-note: while (n--) with *d++ = *x++ == *y++ is sequenced explicitly:
// c-note: test/decrement nn, read both floats, store the comparison,
// c-note: then advance all three pointers, all in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(d: ptr i32, x: ptr f32, y: ptr f32, n: i32) -> void {
    var dp: ptr i32 = d;
    var xp: ptr f32 = x;
    var yp: ptr f32 = y;
    var nn: i32 = n;
    while (true) {
        if (nn == 0) { break; }
        nn -= 1;
        unsafe {
            var xv: f32 = *xp;
            var yv: f32 = *yp;
            *dp = (xv == yv) as i32;
            xp = xp + 1;
            yp = yp + 1;
            dp = dp + 1;
        }
    }
}
fn main() -> i32 {
    var r: [4]i32 = [0, ..];
    var a: [4]f32 = [5.0, 1.0, 3.0, 5.0];
    var b: [4]f32 = [2.0, 4.0, 3.0, 0.0];
    f((&r[0]) as ptr i32, (&a[0]) as ptr f32, (&b[0]) as ptr f32, 4);
    var i: i32 = 0;
    while (i < 4) {
        if (((a[i] == b[i]) as i32) != r[i]) { abort(); }
        i += 1;
    }
    exit(0);
    return 0;
}
