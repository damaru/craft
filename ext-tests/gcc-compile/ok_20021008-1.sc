// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021008-1.c
// tags: portable c89
// c-note: long double maps to f64 and volatile is dropped; buf is
// c-note: zero-initialised to null; the pointer cast and dereference are
// c-note: inside unsafe.
fn main() -> i32 {
    var align_g: [5]i32 = [1, 2, 4, 8, 16];
    var buf: ptr c_char = null;
    var i: i32 = 0;
    var val: f64 = 0.0;
    var offs: i32 = align_g[i as usize];
    var bp: ptr f64 = null;
    unsafe {
        bp = (buf + (offs as usize)) as ptr f64;
        val = *bp;
    }
    return 0;
}
