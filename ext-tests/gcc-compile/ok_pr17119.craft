// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17119.c
// tags: portable c89
// c-note: The parameter named type is renamed type_ (reserved word);
// c-note: switch becomes match on the c_uint format.
extern "C" {
    fn func1() -> void;
    fn func2() -> void;
}
fn _mesa_DrawPixels(width: i32, height: i32, format: c_uint, type_: c_uint, pixels: ptr const void) -> void {
    match (format) {
        0x1900 => { func1(); }
        0x1907 | 0x80E0 | 0x1908 | 0x80E1 | 0x8000 => { func2(); }
        default => { }
    }
}
