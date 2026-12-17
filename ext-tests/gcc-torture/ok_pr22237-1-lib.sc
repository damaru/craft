// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr22237-1-lib.c
// tags: portable c89 needs-libc
// c-note: builtins harness library file, translated standalone as a
// c-note: plain fn (no __builtin_ form is used in the C source; the GCC
// c-note: harness links it under -fno-builtin-memcpy, which check mode
// c-note: does not model). Pointer ordering (dst < src, dst + n > src) is
// c-note: computed on usize casts of the pointers inside unsafe. The
// c-note: *dstp++ = *srcp++ loop is sequenced as load, store, then both
// c-note: increments, all inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn memcpy(dst: ptr void, src: ptr const void, n: usize) -> ptr void {
    var dstp: ptr c_char = null;
    var srcp: ptr c_char = null;
    unsafe {
        dstp = dst as ptr c_char;
        srcp = src as ptr c_char;
    }
    var daddr: usize = 0;
    var saddr: usize = 0;
    unsafe {
        daddr = dst as usize;
        saddr = src as usize;
    }
    if (daddr < saddr) {
        if (daddr + n > saddr) { abort(); }
    } else {
        if (saddr + n > daddr) { abort(); }
    }
    var nn: usize = n;
    while (nn != 0) {
        nn -= 1;
        unsafe {
            var ch: c_char = *srcp;
            *dstp = ch;
            dstp = dstp + 1;
            srcp = srcp + 1;
        }
    }
    return dst;
}
