// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr18291.c
// tags: portable c89
// c-note: The comma *p = 0, p = &k is sequenced as two statements;
// c-note: the *p stores are inside unsafe.
fn baz(k2: i32) -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    var p: ptr i32 = null;
    var k: i32 = 1;
    var k1: i32 = 0;
    if (k2 != 0) {
        p = (&j) as ptr i32;
    } else {
        p = (&i) as ptr i32;
    }
    if (k1 != 0) {
        unsafe {
            *p = 0;
        }
        p = (&k) as ptr i32;
    }
    unsafe {
        *p = 1;
    }
    return k;
}
