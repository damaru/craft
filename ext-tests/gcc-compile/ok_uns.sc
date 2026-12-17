// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/uns.c
// tags: portable c89
// c-note: K&R definition normalized (implicit int parameter); a
// c-note: return 0 is added at fall-off.
fn foo(a: i32) -> i32 {
    if ((a as c_uint) < (234 as c_uint)) {
        return 1;
    }
    return 0;
}
