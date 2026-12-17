// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030219-1.c
// tags: portable c89
// c-note: volatile on the cast is dropped; 0xE0000000 is composed as
// c-note: 14 * 268435456 in c_ulong (the literal would trip E313); the
// c-note: integer-to-pointer cast and the write are inside unsafe.
var global_one: i32 = 0;
fn clobber_register() -> void {
    var gv: i32 = 0;
    unsafe {
        gv = global_one;
    }
    var base: c_ulong = 14;
    base = base * 268435456;
    var addr: c_ulong = base * (gv as c_ulong);
    unsafe {
        var p: ptr c_uchar = addr as ptr c_uchar;
        *p = 0;
    }
}
