// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/storecc.c
// tags: portable c89
// c-note: the *p store is inside unsafe, cast to c_char; the
// c-note: fall-off-end path gains return 0.
fn foo(p: ptr c_char, a: i32) -> i32 {
    unsafe {
        *p = (a as c_char);
    }
    if ((a as c_char) != (0 as c_char)) {
        return 1;
    }
    return 0;
}