// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82096.c
// tags: portable c89 gcc-ext
// c-note: The dg ARM options (-march=armv5t -mthumb -mfloat-abi=soft)
// c-note: have no check-mode effect and are dropped.
// c-note: __sync_bool_compare_and_swap(AL + 1, ...) is spelled as a
// c-note: plain compare-and-swap sequence on AL[1] inside unsafe
// c-note: (atomicity is not observed in check mode). The large
// c-note: constants are held in typed c_longlong locals written
// c-note: decimal (E313 rejects > i32 hex literals with a suffix).
// c-note: The _Bool result becomes the i32 values 1 and 0.
var AL: [24]c_longlong = [0, ..];
fn check_ok() -> i32 {
    unsafe {
        var oldv: c_longlong = 8589934595;
        var newv: c_longlong = 78187493520;
        if (AL[1] == oldv) {
            AL[1] = newv;
            return 1;
        }
        return 0;
    }
}
