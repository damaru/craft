// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ww.c
// tags: portable c89
// c-note: K&R definition normalized. The static int *foo becomes a
// c-note: plain zero-initialised local ptr named foo_l (foo would
// c-note: collide with the function); both stores are inside unsafe.
fn foo(p: ptr c_short) -> void {
    var foo_l: ptr i32 = null;
    unsafe {
        *p = 1234 as c_short;
        *foo_l = 1234;
    }
}
