// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr63761.c
// tags: portable c89
var a: i32 = 0;
var b: i32 = 0;
var c: c_short = 0;
extern "C" {
    fn fn1() -> void;
}
fn fn2(p1: c_ushort) -> void {
    var d: i32 = 0;
    unsafe {
        c = ((p1 >> 8) | (p1 << 8)) as c_short;
    }
    unsafe {
        d = b;
    }
    if (d != 0) {
        fn1();
    }
    unsafe {
        a = ((d >> 8) & 255) | ((d << 8) & 65280);
    }
}
