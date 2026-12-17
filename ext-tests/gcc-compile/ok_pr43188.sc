// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43188.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((aligned(16))) on the pointer variable p is
// c-note: dropped; the alignment of p itself is not observed (only
// c-note: the double dereference is). **p is inside unsafe.
var p: ptr ptr i32 = null;
fn main() -> i32 {
    unsafe {
        return **p;
    }
    return 0;
}
