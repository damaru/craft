// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr85704.c
// tags: portable c99
// c-note: the nested empty struct C.c gets its own named empty struct;
// c-note: the compound literal (struct D) { ... } is spelled as a D_s
// c-note: value (omitted fields zero-fill) assigned through *x in unsafe.
struct Empty {
}
struct C_s {
    c: Empty
}
struct D_s {
    d: i32,
    e: C_s,
    f: i32
}
fn foo(x: ptr D_s) -> void {
    unsafe {
        *x = D_s { e: C_s { c: Empty {} } };
    }
}
