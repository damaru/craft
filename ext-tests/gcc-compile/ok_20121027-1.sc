// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20121027-1.c
// tags: portable c89 gcc-ext
// c-note: the dg stack-size requirement and -fpermissive option are
// c-note: dropped. extern nc becomes a var global re-read inside
// c-note: unsafe each iteration. ff is an extern "C" declaration.
// c-note: dwords is formed from &resp[5] cast inside unsafe.
extern "C" {
    fn ff(v: c_ulonglong) -> void;
}
var nc: i32 = 0;
fn f() -> void {
    var resp: [1024]c_uchar = [0, ..];
    var c: i32 = 0;
    var bl: i32 = 0;
    var dwords: ptr c_ulonglong = null;
    unsafe {
        dwords = (&resp[5]) as ptr c_ulonglong;
    }
    c = 0;
    while (true) {
        var ncv: i32 = 0;
        unsafe {
            ncv = nc;
        }
        if (!(c < ncv)) {
            break;
        }
        var dv: c_ulonglong = 0;
        unsafe {
            dv = dwords[(bl / 64) as usize];
        }
        ff(dv);
        bl += 1;
        c += 1;
    }
}
