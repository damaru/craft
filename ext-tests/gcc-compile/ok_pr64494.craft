// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr64494.c
// tags: portable c89
// c-note: Global a, b and c are read and written inside unsafe. The ternary
// c-note: is sequenced through a temp. The loop counter is a fresh local
// c-note: because the C counter d only counts iterations.
var a: i32 = 0;
var b: i32 = 0;
var c: c_uchar = 0;
fn main() -> i32 {
    unsafe {
        a = 0;
    }
    for (var iter: i32 = 0; iter < 2; iter += 1) {
        var bv: i32 = 0;
        var av: i32 = 0;
        var cval: i32 = 0;
        unsafe {
            bv = b;
            a = a & ((bv >= 1) as i32);
            av = a;
        }
        if (204 > (255 >> av)) {
            cval = 0;
        } else {
            cval = 204 << av;
        }
        unsafe {
            c = cval as c_uchar;
            b = 0;
        }
    }
    return 0;
}
