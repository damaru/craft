// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030314-1.c
// tags: portable c89
// c-note: static inline becomes a plain fn; const on the parameters is
// c-note: dropped; the uninitialised xe is zero-initialised.
fn bar(xs: c_short, xe: c_short) -> void {
    if ((xe != (0 as c_short)) && (xs < xe)) {
    }
}
fn f() -> void {
    var xe: c_short = 0;
    bar(0, xe);
}
