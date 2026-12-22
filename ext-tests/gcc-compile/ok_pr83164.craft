// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83164.c
// tags: portable c89 gcc-ext
// c-note: __PTRDIFF_TYPE__ is spelled isize; the function is addressed
// c-note: first ((&foo) as ptr void) and the pointer difference is
// c-note: computed with isize casts inside unsafe.
fn foo() -> isize {
    var fp: ptr c_char = null;
    unsafe {
        fp = ((&foo) as ptr void) as ptr c_char;
        return (fp as isize) - (0x1230 as isize);
    }
}
