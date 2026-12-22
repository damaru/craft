// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/o.c
// tags: portable c89
// c-note: K&R definition normalised; a is a var parameter (the
// c-note: body assigns the (char) cast back to it). The
// c-note: dereference store is inside unsafe.
fn foo(var a: c_char, p: ptr i32) -> i32 {
    var b: i32 = a as i32;
    unsafe {
        *p = b;
    }
    a = (a as i32) as c_char;
    if (a != (0 as c_char)) {
        return b;
    } else {
        return b + 1;
    }
}
