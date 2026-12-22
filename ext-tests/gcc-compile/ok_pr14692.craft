// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr14692.c
// tags: portable c89
// c-note: dc_ptr1 - pos (pointer subtraction) and pos-- are sequenced
// c-note: through usize casts / pointer steps inside unsafe.
extern "C" {
    fn assert_failed() -> void;
}
fn eidecpos_1(var pos: ptr c_uchar, n: c_long) -> void {
    for (var i: i32 = 0; (i as c_long) < n; i += 1) {
        var dc_ptr1: ptr c_uchar = pos;
        unsafe {
            pos = pos + (0 - 1);
        }
        var diff: usize = 0;
        unsafe {
            diff = (dc_ptr1 as usize) - (pos as usize);
        }
        if (diff == 1) {
            assert_failed();
        }
    }
}
