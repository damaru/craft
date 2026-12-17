// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr22237-lib.c
// tags: portable c89 needs-libc
// c-note: builtins library file translated standalone as fn memcpy (the
// c-note: GCC harness links it; no main is invented). __SIZE_TYPE__
// c-note: becomes usize. The overlap pointer comparisons and the copy
// c-note: loop body are in unsafe; while (n-- != 0) with *p++ stores is
// c-note: sequenced into a countdown loop.
extern "C" {
    fn abort() -> void;
}
fn memcpy(dst: ptr void, src: ptr const void, n: usize) -> ptr void {
    var srcp: ptr const c_char = null;
    var dstp: ptr c_char = null;
    var nn: usize = n;
    unsafe {
        srcp = src as ptr const c_char;
        dstp = dst as ptr c_char;
        if ((dst as usize) < (src as usize)) {
            if ((dst as usize) + nn > (src as usize)) {
                abort();
            }
        } else {
            if ((src as usize) + nn > (dst as usize)) {
                abort();
            }
        }
        while (nn != 0 as usize) {
            *dstp = *srcp;
            dstp = dstp + 1;
            srcp = srcp + 1;
            nn -= 1;
        }
    }
    return dst;
}
