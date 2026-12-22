// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59569-2.c
// tags: portable c89
// c-note: b is a var parameter because the loop decrements it;
// c-note: each iteration stores through a[b] before the decrement,
// c-note: as in C. The indexed store is inside unsafe.
fn foo(a: ptr i32, var b: i32) -> void {
    while (b != 0) {
        unsafe {
            a[b as usize] = 1;
        }
        b -= 1;
    }
}
