// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32796.c
// tags: portable c99 gcc-ext
// c-note: __SIZE_TYPE__ is usize and 1ULL is (1 as usize). The
// c-note: parameter named ptr is renamed p (ptr is a type
// c-note: keyword); the cast and arithmetic are inside unsafe.
fn f(p: ptr void) -> usize {
    unsafe {
        var av: usize = p as usize;
        return ((av - (1 as usize)) | (1 as usize));
    }
}
