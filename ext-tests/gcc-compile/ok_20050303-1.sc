// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050303-1.c
// tags: portable c89
// c-note: the while assignment condition is sequenced explicitly;
// c-note: 2147483647 * 2U + 1U is folded to the typed c_longlong
// c-note: local lim (4294967295, avoiding E313 on the literal).
fn crc() -> void {
    var toread: i32 = 0;
    var nleft: c_longlong = 0;
    var buf: [131072]c_uchar = [0, ..];
    var lim: c_longlong = 4294967295;
    nleft = 0;
    while (true) {
        var tv: c_longlong = nleft;
        if (!(nleft < lim)) {
            tv = lim;
        }
        toread = tv as i32;
        if (toread == 0) {
            break;
        }
    }
}
