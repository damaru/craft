// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/stor.c
// tags: portable c89 needs-cpp
// c-note: dg option line dropped. K&R foo(p) is normalized to a
// c-note: typed parameter; #define C is a const. Indexing is in
// c-note: unsafe.
const C: i32 = 1;
fn foo(p: ptr i32) -> void {
    unsafe {
        p[0] = C;
        p[1] = C;
        p[2] = C;
        p[3] = C;
        p[4] = C;
        p[5] = C;
    }
}