// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mbyte.c
// tags: portable c89
// c-note: K&R definitions are normalised to typed parameters; foo2's
// c-note: untyped x is implicit int. Indexing is inside unsafe.
fn foo1(p: ptr c_char) -> c_char {
    unsafe {
        p[0 as usize] = p[1 as usize];
        return p[0 as usize];
    }
}
fn foo2(p: ptr c_char, x: i32) -> c_char {
    unsafe {
        p[0 as usize] = x as c_char;
        return p[0 as usize];
    }
}
