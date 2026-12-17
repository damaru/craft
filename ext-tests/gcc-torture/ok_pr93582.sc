// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93582.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; the global accesses in foo and main are
// c-note: inside unsafe; a &= 7 on the c_short global is written
// c-note: with an explicit c_short mask.
extern "C" {
    fn abort() -> void;
}
var a: c_short = 0 as c_short;
var b: i32 = 0;
var c: i32 = 0;
fn foo() -> void {
    unsafe {
        b = c;
        a = (a & (7 as c_short));
    }
}
fn main() -> i32 {
    unsafe {
        c = 27;
        a = 14 as c_short;
    }
    foo();
    var bv: i32 = 0;
    var av: c_short = 0 as c_short;
    unsafe {
        bv = b;
        av = a;
    }
    if (bv != 27 || av != (6 as c_short)) {
        abort();
    }
    return 0;
}
