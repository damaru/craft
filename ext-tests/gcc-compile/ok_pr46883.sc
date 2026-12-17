// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46883.c
// tags: portable c89
// c-note: pointer indexing is inside unsafe.
fn bar(q: ptr c_uchar, data16s: ptr const c_ushort, len: i32) -> void {
    var i: i32 = 0;
    for (i = 0; i < len; i += 1) {
        unsafe {
            var v: c_ushort = data16s[i as usize];
            var t: c_ushort = ((v & (255 as c_ushort)) << (8 as c_ushort)) | ((v >> (8 as c_ushort)) & (255 as c_ushort));
            q[((2 * i) as usize)] = (t & (255 as c_ushort)) as c_uchar;
            q[((2 * i + 1) as usize)] = (t >> (8 as c_ushort)) as c_uchar;
        }
    }
}
