// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021110.c
// tags: portable c89
// c-note: the parameter is copied into a local pointer because SafeC
// c-note: parameters are immutable; the increment is inside unsafe.
struct empty {
}
fn foo(p: ptr empty) -> void {
    var q: ptr empty = p;
    unsafe {
        q = q + 1;
    }
}
