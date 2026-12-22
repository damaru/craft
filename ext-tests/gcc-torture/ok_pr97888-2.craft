// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97888-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa is dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn foo(i: i32) -> void {
    if ((i % 7) >= 0) {
        if (i >= 0) {
            abort();
        }
    }
}
fn main() -> i32 {
    foo(0 - 7);
    foo(0 - 21);
    return 0;
}
