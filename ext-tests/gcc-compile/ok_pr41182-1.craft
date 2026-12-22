// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41182-1.c
// tags: portable c89 needs-libc
// c-note: dg -fpermissive line dropped. size_t becomes usize. Pointer
// c-note: subtraction (pe - &pr[2]) goes through usize casts in unsafe
// c-note: (pointer subtraction is undefined). strlen is extern "C".
extern "C" {
    fn strlen(s: ptr const c_char) -> usize;
}
fn _lae_process_opts(pr: ptr c_char, pe: ptr c_char) -> i32 {
    var d: usize = 0;
    unsafe {
        var base: ptr c_char = pr + (2 as usize);
        d = (pe as usize) - (base as usize);
    }
    var sl: usize = strlen("on");
    var m: usize = d;
    if (m <= sl) {
        m = sl;
    }
    if (sl < m) {
        return 1;
    }
    return 0;
}
