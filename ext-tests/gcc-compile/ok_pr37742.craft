// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37742.c
// tags: portable c89 gcc-ext
// c-note: __restrict__ is dropped. p and q are var parameters
// c-note: because the body steps them; *++q = *++p + 1 is sequenced
// c-note: as step both pointers, then store, inside unsafe.
fn foo(var p: ptr i32, var q: ptr i32, p1: ptr i32, q1: ptr i32) -> void {
    p = p1;
    q = q1;
    for (var i: i32 = 0; i < 4; i += 1) {
        unsafe {
            q = q + (1 as usize);
            p = p + (1 as usize);
            *q = *p + 1;
        }
    }
}
fn bar(var p: ptr i32, var q: ptr i32, p1: ptr i32, q1: ptr i32) -> void {
    p = p1;
    q = q1;
    for (var i: i32 = 0; i < 4; i += 1) {
        unsafe {
            q = q + (1 as usize);
            p = p + (1 as usize);
            *q = *p + 1;
        }
    }
}
