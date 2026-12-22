// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/omit.c
// tags: portable c89
// c-note: K&R definition normalised; the dereference and the
// c-note: b[1] store are inside unsafe. The implicit foo call is
// c-note: given an extern "C" shape matching its call site.
extern "C" {
    fn foo(x: i32) -> i32;
}
fn omit(a: c_char, b: ptr c_char) -> i32 {
    var x: c_char = 0;
    var i: i32 = 0;
    unsafe {
        x = *b;
        b[1 as usize] = x;
    }
    var r: i32 = foo(x as i32);
    return (x as i32) + 1;
}
