// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/llbug.c
// tags: portable c89
// c-note: return (int)&u is a pointer-to-integer cast inside unsafe via
// c-note: ptr void; the union local is zero-initialized.
union foo { d: c_longlong }
fn bar(d: c_longlong) -> i32 {
    var u: foo = foo { d: 0 };
    var r: i32 = 0;
    unsafe {
        u.d = d;
        r = ((&u) as ptr void) as i32;
    }
    return r;
}
