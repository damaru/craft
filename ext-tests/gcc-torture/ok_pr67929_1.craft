// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr67929_1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone dropped; the float product is held in
// c-note: an f32 local then converted to i32 as in C;
// c-note: __builtin_abort becomes abort from an extern "C" block.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(a: f32) -> i32 {
    var p: f32 = a * 4.9;
    return p as i32;
}
fn main() -> i32 {
    if (foo_fn(10.0) != 49) {
        abort();
    }
    return 0;
}
