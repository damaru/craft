// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52773.c
// tags: portable c89
// c-note: dst[i].x / src[i].x are accessed by stepping cursor
// c-note: pointers inside unsafe; mat_a_x is a var global read
// c-note: inside unsafe. The product is promoted to i32.
struct s {
    x: c_short,
    _pad: [2]c_short
}
var mat_a_x: c_short = 0;
fn transform(src: ptr const s, dst: ptr s, n: i32) -> void {
    var i: i32 = 0;
    var sp: ptr const s = src;
    var dp: ptr s = dst;
    var mx: i32 = 0;
    unsafe {
        mx = mat_a_x as i32;
    }
    while (i < n) {
        unsafe {
            (*dp).x = (((*sp).x as i32) * mx >> 6) as c_short;
            sp = sp + 1;
            dp = dp + 1;
        }
        i += 1;
    }
}
