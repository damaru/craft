// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32453.c
// tags: portable c89
// c-note: inptr - bytebuf pointer subtraction is spelled with
// c-note: usize casts inside unsafe (TI-10). The discarded
// c-note: ternary is sequenced: __assert_fail runs exactly when
// c-note: the difference is not greater than foo.
extern "C" {
    fn __assert_fail() -> void;
}
fn ucs2reverse_internal_loop_single(irreversible: ptr c_long, foo: i32) -> void {
    var bytebuf: [2]c_uchar = [0, ..];
    var inptr: ptr const c_uchar = (&bytebuf[0]) as ptr const c_uchar;
    if (irreversible == null) {
    } else {
        unsafe {
            inptr = inptr + (2 as usize);
        }
    }
    var bb: ptr const c_uchar = (&bytebuf[0]) as ptr const c_uchar;
    if (inptr != bb) {
        var d: i32 = 0;
        unsafe {
            d = ((inptr as usize) - (bb as usize)) as i32;
        }
        if (!(d > foo)) {
            __assert_fail();
        }
    }
}
