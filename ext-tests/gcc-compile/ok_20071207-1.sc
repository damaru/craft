// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071207-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the dg-require-stack-size line is dropped (a harness
// c-note: option). __builtin_strlen/__builtin_strcpy are rewritten as
// c-note: libc strlen/strcpy via cinclude string.h. width and the
// c-note: strlen result are combined in c_uint. Array element pointers
// c-note: for strcpy are formed inside unsafe.
use st = cinclude("string.h");
fn centerln(width: i32, ch: i32, s: ptr c_char) -> void {
    var sidebar: c_uint = 0;
    var sp: ptr const c_char = null;
    var slen: usize = 0;
    var linet1: [1000]c_char = [0, ..];
    var linet2: [100]c_char = [0, ..];
    var d1: ptr c_char = null;
    var s2: ptr const c_char = null;
    unsafe {
        sp = s as ptr const c_char;
    }
    slen = st.strlen(sp);
    sidebar = ((width as c_uint) - (slen as c_uint)) / 2;
    for (var i: i32 = 0; (i as c_uint) < sidebar; i += 1) {
        linet2[i as usize] = ch as c_char;
    }
    unsafe {
        d1 = (&linet1[0 as usize]) as ptr c_char;
        s2 = (&linet2[0 as usize]) as ptr const c_char;
    }
    st.strcpy(d1, s2);
}
