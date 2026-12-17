// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52979-1.c
// tags: portable c89
// c-note: all bit-fields become plain c_uint fields (only f = 1 is
// c-note: written; the 4-bit mask on 1 is the identity, and no
// c-note: layout is observed).
struct S {
    a: c_uint,
    b: c_uint,
    c: c_uint,
    d: c_uint,
    e: c_uint,
    f: c_uint,
    g: c_uint,
    h: c_uint,
    i: c_char,
    j: i32
}
fn foo(s: ptr S) -> void {
    unsafe {
        (*s).f = 1 as c_uint;
    }
}
