// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111151.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __INT_MAX__ is resolved to the u64 value 2147483647 and cast to
// c-note: c_uint; the ternaries become if expressions with the products
// c-note: sequenced explicitly; c_uint arithmetic wraps as in C unsigned.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var im: u64 = 2147483647;
    var au: u64 = (1 + im) / 2;
    var a: c_uint = au as c_uint;
    var b: c_uint = 1 as c_uint;
    var a2: c_uint = a * (2 as c_uint);
    var b2: c_uint = b * (2 as c_uint);
    var mx: c_uint = if (a2 > b2) { a2 } else { b2 };
    var c: c_uint = mx * (2 as c_uint);
    if (c != (0 as c_uint)) {
        abort();
    }
    var d: i32 = (((0 - 2147483647) - 1) / 2);
    var e2: i32 = 10;
    var p1: i32 = d * 2;
    var p2: i32 = e2 * 5;
    var f2: i32 = (if (p1 > p2) { p1 } else { p2 }) * 6;
    if (f2 != 300) {
        abort();
    }
    var g2: i32 = (((0 - 2147483647) - 1) / 2);
    var h2: i32 = 0;
    var p3: i32 = g2 * 2;
    var p4: i32 = h2 * 5;
    var i2: i32 = (if (p3 > p4) { p3 } else { p4 }) / (0 - 1);
    if (i2 != 0) {
        abort();
    }
    return 0;
}
