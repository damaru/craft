// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr24851.c
// tags: portable c89 needs-libc
// c-note: &q[-1] pointer arithmetic and the pointer ordering
// c-note: comparison are in an unsafe block; q + -1 is written
// c-note: q + (0 - 1).
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: [10]i32 = [0, ..];
    var p: ptr i32 = null;
    var q: ptr i32 = null;
    unsafe {
        q = (&a[1]) as ptr i32;
        p = q + (0 - 1);
        if (p >= ((&a[9]) as ptr i32)) {
            abort();
        }
    }
    return 0;
}
