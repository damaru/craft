// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47140.c
// tags: portable c89
// c-note: the function named test is renamed tst (reserved name).
// c-note: baz is an extern "C" declaration; (unsigned char) and the
// c-note: comparison are sequenced through i32 temporaries.
var w: i32 = 0;
extern "C" {
    fn baz() -> i32;
}
fn foo(x: i32, y: c_short) -> i32 {
    var r: i32 = if (y == (0 as c_short)) { x } else { x + (y as i32) };
    return r;
}
fn bar(x: c_ushort, y: c_uchar) -> c_ushort {
    return x - (y as c_ushort);
}
fn tst() -> void {
    var i: i32 = 0;
    for (i = 0; i < 50; i += 1) {
        var t1: i32 = 1 + baz();
        var uc: c_uchar = t1 as c_uchar;
        var rhs: i32 = bar(0, 1) as i32;
        var fv: i32 = if ((uc as i32) >= rhs) { 1 } else { 0 };
        var fr: i32 = foo(fv, 0);
        unsafe {
            w = w + fr;
        }
    }
}
