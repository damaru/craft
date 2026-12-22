// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr22589-1.c
// tags: portable c89
// c-note: the pointer-to-int cast is sequenced inside unsafe and
// c-note: widened to i64 for the < 0 comparison.
fn bar(foo: ptr c_char) -> i32 {
    var v: i64 = 0;
    unsafe {
        v = ((foo as usize) as i32) as i64;
    }
    var r: i32 = 0;
    if (v < 0) {
        r = 1;
    }
    return r;
}
