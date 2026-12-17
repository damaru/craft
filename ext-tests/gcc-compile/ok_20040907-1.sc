// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040907-1.c
// tags: portable c89
// c-note: K&R parameter declarations normalized to typed params; the
// c-note: pointer parameters are var (stepped in the body, as in C).
// c-note: *gtRes++ = *gtL++ sequenced inside unsafe.
fn ProdWord_bla(var gtL: ptr i32, var gtRes: ptr i32, var lnL: i32) -> void {
    while (1 < lnL) {
        unsafe {
            *gtRes = *gtL;
            gtRes = gtRes + 1;
            gtL = gtL + 1;
        }
        lnL -= 1;
    }
    if (0 < lnL) {
        var e0: i32 = 0;
        var e1: i32 = 0;
        unsafe {
            e0 = gtL[0 as usize];
            e1 = gtL[1 as usize];
        }
        if (e0 == e1) {
            unsafe {
                *gtRes = 0;
                gtRes = gtRes + 1;
            }
        }
    }
}
