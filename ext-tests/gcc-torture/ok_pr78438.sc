// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78438.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ annotations and the empty asm memory barrier are
// c-note: dropped; the __CHAR_BIT__/sizeof guard is resolved by hand (it
// c-note: is false on this target); global accesses are in unsafe.
var a: c_char = 0 as c_char;
var b: i32 = 197412621;
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        var t: c_short = (b >> 11) as c_short;
        a = (((0 as c_short) > t) as i32) as c_char;
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (a != 0 as c_char) {
            abort();
        }
    }
    return 0;
}
