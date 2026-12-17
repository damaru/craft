// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/trunc.c
// tags: portable c89 needs-libc gcc-ext
// c-note: printf via cinclude stdio.h. (unsigned char)main, main and
// c-note: (char)foo cast a function value to an integer; spelled via
// c-note: the address first (ptr void -> c_ulong -> target) inside
// c-note: unsafe. K&R definitions normalized; main falls off to 0.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var au: c_int = 0;
    var av: c_int = 0;
    unsafe {
        au = (((&main) as ptr void) as c_ulong) as c_uchar as c_int;
        av = (((&main) as ptr void) as c_ulong) as c_uint as c_int;
    }
    io.printf("%x, %x\n", au, av);
    return 0;
}
fn foo(p: ptr c_char) -> void {
    unsafe {
        p[0 as usize] = (((&foo) as ptr void) as c_ulong) as c_uchar as c_char;
        p[1 as usize] = (((&foo) as ptr void) as c_ulong) as c_uchar as c_char;
    }
}
