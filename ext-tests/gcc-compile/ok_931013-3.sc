// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931013-3.c
// tags: portable c89
// c-note: the uninitialised addr is zero-initialised; the cast of
// c-note: &addr to ptr s and the dereference are inside unsafe.
struct s {
    f: i32
}
fn f() -> s {
    var addr: i32 = 0;
    var res: s = s { f: 0 };
    unsafe {
        var ap: ptr s = (&addr) as ptr s;
        res = *ap;
    }
    return res;
}
