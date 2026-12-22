// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nestfunc-6.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the GNU nested compare and its goto to the enclosing
// c-note: __label__ nonlocal become a top-level compare_fn that
// c-note: calls exit(0) directly (the nonlocal target); the
// c-note: trampoline requirement is dropped. size_t spells usize.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn qsort(base: ptr void, nmemb: usize, size: usize, compar: (ptr const void, ptr const void) -> i32) -> void;
}
fn compare_fn(a: ptr const void, b: ptr const void) -> i32 {
    exit(0);
    return 0;
}
fn main() -> i32 {
    var array3: [3]c_char = [0, ..];
    unsafe {
        qsort((&array3[0]) as ptr void, 3 as usize, 1 as usize, compare_fn);
    }
    abort();
    return 0;
}
