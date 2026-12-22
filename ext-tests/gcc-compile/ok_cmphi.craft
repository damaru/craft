// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cmphi.c
// tags: portable c89
// c-note: implicit-int return becomes i32 (the comparison returned
// c-note: as 1/0). The *p dereference is inside unsafe; both operands
// c-note: widen to i32 for the comparison.
fn foo(p: ptr c_short, a: c_short) -> i32 {
    var v: c_short = 0;
    var r: bool = false;
    unsafe {
        v = *p;
        r = (a as i32) < (v as i32);
    }
    return r as i32;
}
