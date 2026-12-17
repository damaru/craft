// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr92063.c
// tags: portable c89 gcc-ext
// c-note: the ternaries are sequenced through locals inside
// c-note: unsafe; the character constants compare as their
// c-note: codes ('y' = 121, 'c' = 99) and the bool result of
// c-note: && converts back to i32.
fn foo(a: i32, b: i32, c: ptr i32, d: ptr c_short) -> i32 {
    var v1: i32 = 0;
    var v2: i32 = 0;
    unsafe {
        if (c[0] != 0) {
            v1 = b;
        } else {
            v1 = 0;
        }
        var cond: i32 = 0;
        if (a != 0) {
            cond = d[0] as i32;
        } else {
            cond = c[0];
        }
        if (cond != 0) {
            v2 = b;
        } else {
            v2 = 0;
        }
    }
    return ((v1 == 121) && (v2 == 99)) as i32;
}
