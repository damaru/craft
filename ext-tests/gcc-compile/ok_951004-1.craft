// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/951004-1.c
// tags: portable c89
// c-note: short fields are c_short. pnt is a var parameter because C
// c-note: assigns through &pnt. Reading the var global a is in unsafe.
struct S {
    v: c_short,
    h: c_short
}
var a: S = S { v: 0, h: 0 };
fn f(var pnt: S) -> void {
    var mpnt: S = S { v: 0, h: 0 };
    var mtp: S = S { v: 0, h: 0 };
    pnt.v = (pnt.v - (1 as c_short)) as c_short;
    mpnt = pnt;
    unsafe {
        mtp = a;
    }
    if (mtp.v != mpnt.v) {
        var tpnt: S = S { v: 0, h: 0 };
        tpnt = mtp;
        mtp = mpnt;
        mpnt = tpnt;
    }
}
