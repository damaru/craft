// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931203-1.c
// tags: portable c89
// c-note: K&R definition normalised (a is a var ptr c_uint because the
// c-note: body steps it, i is c_uint); a++[i] = 0 is sequenced as the
// c-note: store through a[i] and then a = a + 1, inside unsafe. The
// c-note: implicit-int return gains a return 0.
fn v(var a: ptr c_uint, i: c_uint) -> i32 {
    unsafe {
        a[i as usize] = 0 as c_uint;
        a = a + 1;
    }
    return 0;
}
