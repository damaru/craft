// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930503-1.c
// tags: portable c89
// c-note: the dead if (0) branch is dropped, leaving the else
// c-note: loop. while (--l >= 0) on an unsigned l is always true;
// c-note: it is sequenced as decrement-then-copy in an infinite
// c-note: loop. The stepped pointer parameters are var parameters
// c-note: and the copies/steps are inside unsafe.
fn f(var s: ptr const c_char, var d: ptr c_char, var l: c_uint) -> void {
    while (true) {
        l = l - (1 as c_uint);
        unsafe {
            *d = *s;
            d = d + 1;
            s = s + 1;
        }
    }
}
