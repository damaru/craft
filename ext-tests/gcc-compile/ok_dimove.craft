// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dimove.c
// tags: portable c89
// c-note: Indexing through ptr is inside unsafe.

fn foo(p: ptr c_longlong) -> void {
    unsafe {
        p[0 as usize] = p[1 as usize];
    }
}
