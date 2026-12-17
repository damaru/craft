// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58946.c
// tags: portable c99 gcc-ext
// c-note: __INT_MAX__ + 1U is composed in i32 (2147483647 + 1)
// c-note: and then cast to c_uint, avoiding the out-of-range
// c-note: literal. The (int) casts are spelled as i32.
fn foo(c: c_uint) -> i32 {
    var d: c_uint = 0;
    var e: c_uint = 0;
    var f: c_uint = 0;
    if ((c as i32) < 0) {
        d = 0;
    } else {
        d = c;
    }
    if (d == (0 as c_uint)) {
        var imax: i32 = 2147483647;
        e = (imax as c_uint) + (1 as c_uint);
    } else {
        e = d;
    }
    if ((e as i32) < 0) {
        f = 0;
    } else {
        f = e;
    }
    return f as i32;
}
