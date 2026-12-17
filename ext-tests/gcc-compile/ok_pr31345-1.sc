// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr31345-1.c
// tags: portable c89
// c-note: uninitialized locals are zero-initialized. head is
// c-note: widened to [3]i32 so the head[2] read (one past the C
// c-note: [2]) typechecks. kbuf[_DP_i] is read inside unsafe;
// c-note: the (hash) parenthesised assignments drop the parens.
fn dpsnaffle(kbuf: ptr const c_char) -> void {
    var hash: i32 = 0;
    var thash: i32 = 0;
    var head: [3]i32 = [0, ..];
    var off: i32 = 0;
    var _DP_i: i32 = 0;
    hash = 19780211;
    var kb: c_char = 0 as c_char;
    unsafe {
        kb = kbuf[_DP_i as usize];
    }
    hash = hash + (kb as i32);
    hash = (hash * 43321879) & 2147483647;
    while (off != 0) {
        if (hash > thash) {
        } else if (hash < thash) {
            off = head[2];
        }
    }
}
