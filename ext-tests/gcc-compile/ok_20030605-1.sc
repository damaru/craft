// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030605-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_trap becomes abort; the integer-to-pointer
// c-note: cast and the field write are inside unsafe.
struct blah_s {
    b_data: ptr c_char
}
extern "C" {
    fn abort() -> void;
}
fn set_bh_page(bh: ptr blah_s, offset: c_ulong) -> void {
    if (((1 as c_ulong) << (12 as c_ulong)) <= offset) {
        abort();
    }
    unsafe {
        (*bh).b_data = offset as ptr c_char;
    }
}
