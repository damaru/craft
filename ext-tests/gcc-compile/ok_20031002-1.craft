// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031002-1.c
// tags: portable c89
// c-note: flags is a var global read/written in unsafe; the
// c-note: missing return becomes return 0.
var flags: c_char = 0;
fn bug12292(t: i32) -> i32 {
    var mask: i32 = ~(1 << (t + 4));
    var fv: c_char = 0;
    unsafe {
        fv = flags;
    }
    fv = fv & (mask as c_char);
    unsafe {
        flags = fv;
    }
    return 0;
}
