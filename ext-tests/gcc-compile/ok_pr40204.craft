// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40204.c
// tags: portable c89
// c-note: the dg int32plus line is dropped. The 4/28-bit fields
// c-note: become plain c_uint fields; the store to a is masked to
// c-note: 4 bits, which is what the bit-field assignment did. The
// c-note: globals s and c are read/written inside unsafe.
struct S {
    a: c_uint,
    b: c_uint
}
var s: S = S {};
var c: c_char = 0;
fn f() -> void {
    unsafe {
        var cv: i32 = c as i32;
        var expr: i32 = (cv >> 4) & ~(1 << 4);
        s.a = (expr as c_uint) & (15 as c_uint);
    }
}
