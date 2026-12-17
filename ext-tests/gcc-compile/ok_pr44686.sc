// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44686.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abort is rewritten as abort() from cinclude
// c-note: stdlib.h (incidental builtin); __SIZE_TYPE__ is usize. The
// c-note: missing return on the fall-off path is a null return. The
// c-note: dg profiling options do not change the code shape.
use st = cinclude("stdlib.h");
fn memcpy(a: ptr void, b: ptr const void, len: usize) -> ptr void {
    var eq: bool = false;
    unsafe {
        eq = a == (b as ptr void);
    }
    if (eq) {
        st.abort();
    }
    return null;
}
