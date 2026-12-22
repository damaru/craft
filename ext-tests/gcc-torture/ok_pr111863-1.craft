// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111863-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: parameter a is assigned, so it is a var parameter; the bool
// c-note: return converts with as i32; __builtin_printf becomes the stdio
// c-note: printf via cinclude with a named format array; noipa dropped.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn f(var a: i32) -> i32 {
    a = a & 2;
    return ((a != 1) as i32);
}
fn main() -> i32 {
    var t: i32 = f(1);
    if (t == 0) {
        abort();
    }
    var fmt: [4]c_char = ['%' as c_char, 'd' as c_char, '\n' as c_char, 0];
    unsafe {
        io.printf((&fmt[0]) as ptr const c_char, t);
    }
    return 0;
}
