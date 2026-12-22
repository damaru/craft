// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78883.c
// tags: portable c89
// c-note: The p[i] reads are inside unsafe as the loop condition and
// c-note: the early return need the dereferenced value. The return
// c-note: on the first odd element is kept inside unsafe.
fn foo(p: ptr i32) -> i32 {
    unsafe {
        for (var i: i32 = 0; i < 5; i = i + 1) {
            if ((p[i as usize] & 1) != 0) {
                return i;
            }
        }
        return -1;
    }
}
