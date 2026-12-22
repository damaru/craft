// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr35231.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(bits_per_pixel: i32, depth: i32) -> i32 {
    if ((bits_per_pixel | depth) == 1) {
        abort();
    }
    return bits_per_pixel;
}
fn main() -> i32 {
    if (foo(2, 0) != 2) {
        abort();
    }
    return 0;
}
