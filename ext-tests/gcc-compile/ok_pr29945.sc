// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr29945.c
// tags: portable c89
// c-note: __ctype_ptr is a defined var global (TI-43). The octal
// c-note: 04 is folded to decimal 4 (TI-23). The table read is
// c-note: inside unsafe.
var __ctype_ptr: ptr const c_char = null;
extern "C" {
    fn unget_char(c: i32) -> void;
}
fn parse_real(c: c_uchar) -> void {
    var t: c_char = 0 as c_char;
    unsafe {
        t = __ctype_ptr[c as usize];
    }
    if (((t as i32) & 4) != 0 && (c != ('.' as c_uchar))) {
        unget_char(c as i32);
    }
}
