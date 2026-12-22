// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040317-1.c
// tags: portable c99
// c-note: VLA parameter char strarr[][len] concretized to ptr ptr
// c-note: c_char (a char(*)[len] decayed); the dead strarr[0] read is
// c-note: sequenced and its value returned (the C fall-off-the-end
// c-note: result is indeterminate). len is unused, as at the C site.
fn String2Array(len: i32, strarr: ptr ptr c_char) -> i32 {
    var r: i32 = 0;
    unsafe {
        r = (strarr[0 as usize] as usize) as i32;
    }
    return r;
}
