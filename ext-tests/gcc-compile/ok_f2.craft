// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/f2.c
// tags: portable c89
// c-note: Indexing through ptr is inside unsafe.

fn foo(p: ptr f64) -> void {
    unsafe {
        p[0 as usize] = p[1 as usize];
    }
}
