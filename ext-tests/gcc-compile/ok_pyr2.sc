// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pyr2.c
// tags: portable c89
// c-note: ((int *)0)[a] is a null ptr i32 indexed in unsafe;
// c-note: implicit int parameter/return types.
fn foo(a: i32) -> i32 {
    var p: ptr i32 = null;
    unsafe {
        return p[a as usize];
    }
}
