// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr19736.c
// tags: portable c89 needs-libc
// c-note: strcpy comes from cinclude string.h. p += sizeof("1") is
// c-note: sequenced as p + 2 (sizeof the literal is 2) inside unsafe;
// c-note: the "2"/"3" branches go through local c_char arrays.
use st = cinclude("string.h");
fn sdbout_one_type(var p: ptr c_char) -> void {
    var t: i32 = 1;
    var q: ptr c_char = null;
    var s2: [2]c_char = ['2' as c_char, 0 as c_char];
    var s3: [2]c_char = ['3' as c_char, 0 as c_char];
    for (var i: i32 = 0; i < 2; i += 1) {
        st.strcpy(p, "1");
        unsafe {
            p = p + 2;
        }
    }
    if (t != 0) {
        q = (&s2[0]) as ptr c_char;
    } else {
        q = (&s3[0]) as ptr c_char;
    }
    st.strcpy(p, q);
}
