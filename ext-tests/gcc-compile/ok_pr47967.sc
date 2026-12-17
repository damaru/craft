// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47967.c
// tags: portable c89 needs-libc
// c-note: dg lines are dropped. bar is defined before foo (SafeC
// c-note: has no forward declarations); foo calls bar(1) through
// c-note: the unspecified-args prototype, concretised to the double
// c-note: argument 1.0. abort comes from cinclude stdlib.h.
use st = cinclude("stdlib.h");
fn bar(i: f64) -> void {
    if (i != 0.0) {
        st.abort();
    }
}
fn foo() -> void {
    bar(1.0);
}
