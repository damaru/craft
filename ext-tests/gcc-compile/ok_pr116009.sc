// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr116009.c
// tags: portable c89
// c-note: The C parameter named var (a SafeC keyword) is vp. do-while(1)
// c-note: becomes while(true). Var globals are re-read inside unsafe at
// c-note: each occurrence (ff is extern and may modify them).
var tt: i32 = 0;
var tt1: i32 = 0;
var y6: i32 = 0;
var ttt: i32 = 0;
extern "C" {
    fn ff() -> void;
}
fn g(var vp: i32) -> void {
    while (true) {
        var t1: i32 = 0;
        if (vp == 45 || vp == 3434) {
            t1 = 1;
        }
        var tt1v: i32 = 0;
        unsafe {
            tt1v = tt;
        }
        if (tt1v != 0) {
            if (t1 != 0) {
                ff();
            }
        }
        var tt2v: i32 = 0;
        unsafe {
            tt2v = tt;
        }
        if (tt2v < 0) {
            break;
        }
        if (t1 != 0) {
            ff();
        }
        var tt3v: i32 = 0;
        unsafe {
            tt3v = tt;
        }
        if (tt3v < 0) {
            break;
        }
        ff();
        var tt1b: i32 = 0;
        unsafe {
            tt1b = tt1;
        }
        if (tt1b != 0) {
            unsafe {
                vp = y6;
            }
        }
        if (t1 != 0) {
            ff();
        }
    }
}
