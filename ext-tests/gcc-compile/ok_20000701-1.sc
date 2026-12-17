// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000701-1.c
// tags: portable c89 gcc-ext
// c-note: dereferencing void pointers is a GNU extension with no SafeC
// c-note: form; each *pv read becomes an i32 dereference whose value is
// c-note: discarded into d (the C values are unobserved). Ternaries and
// c-note: comma expressions are sequenced. const/volatile on the
// c-note: parameters are dropped in the casts.
fn dr106_1(pv: ptr void, i: i32) -> void {
    var d: i32 = 0;
    unsafe {
        d = *(pv as ptr i32);
        if (i != 0) {
            d = *(pv as ptr i32);
        } else {
            d = *(pv as ptr i32);
        }
        d = *(pv as ptr i32);
        d = *(pv as ptr i32);
    }
}
fn dr106_2(pcv: ptr const void, pvv: ptr void, i: i32) -> void {
    var d: i32 = 0;
    unsafe {
        d = *(pcv as ptr i32);
        if (i != 0) {
            d = *(pcv as ptr i32);
        } else {
            d = *(pcv as ptr i32);
        }
        d = *(pcv as ptr i32);
        d = *(pcv as ptr i32);
        d = *(pvv as ptr i32);
        if (i != 0) {
            d = *(pvv as ptr i32);
        } else {
            d = *(pvv as ptr i32);
        }
        d = *(pvv as ptr i32);
        d = *(pvv as ptr i32);
    }
}
