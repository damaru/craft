// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20111209-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the mode(SI) attribute on char_ptr32 is dropped (no SafeC
// c-note: spelling); it becomes a ptr c_char alias. getenv is an
// c-note: extern "C" declaration; strlen comes from cinclude string.h.
type char_ptr32 = ptr c_char;
use sl = cinclude("string.h");
extern "C" {
    fn getenv(name: ptr const c_char) -> ptr c_char;
}
fn __gnat_getenv(name: ptr c_char, len: ptr i32, value: ptr ptr c_char) -> void {
    var gv: ptr c_char = getenv(name as ptr const c_char);
    unsafe {
        *value = gv;
    }
    var lv: ptr c_char = null;
    unsafe {
        lv = *value;
    }
    var ln: usize = sl.strlen(lv as ptr const c_char);
    unsafe {
        *len = ln as i32;
    }
}
