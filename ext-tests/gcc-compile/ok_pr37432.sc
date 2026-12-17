// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37432.c
// tags: portable c89
// c-note: static is dropped; the casts to unsigned char are explicit.
extern "C" {
    fn print_wkb_bytes(p: ptr c_uchar, a: i32, b: i32) -> void;
}
fn print_wkb_byte(val: c_uchar) -> void {
    print_wkb_bytes((&val) as ptr c_uchar, 1, 1);
}
fn InsertMultiPoint(b: i32) -> void {
    var a: c_char = 1;
    if (b != 0) {
        a = 0;
    }
    print_wkb_byte(a as c_uchar);
}
