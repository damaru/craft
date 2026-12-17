// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42730.c
// tags: portable c89
// c-note: taking &u.pv and storing through x are inside unsafe.
union bzz {
    pa: ptr c_uint,
    pv: ptr void
}
fn foo() -> void {
    var u: bzz = bzz { pv: null };
    var x: ptr ptr void = null;
    var y: ptr void = null;
    unsafe {
        x = (&u.pv) as ptr ptr void;
        *x = y;
    }
}
