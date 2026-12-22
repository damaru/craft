// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr25861.c
// tags: portable c89
// c-note: !(&a) is sequenced through a bool-style i32 result; the
// c-note: address of the parameter is formed inside unsafe.
fn f(a: ptr void) -> i32 {
    var r: i32 = 1;
    unsafe {
        var ap: ptr ptr void = (&a) as ptr ptr void;
        if (ap != null) {
            r = 0;
        }
    }
    return r;
}
