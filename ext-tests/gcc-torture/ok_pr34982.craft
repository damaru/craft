// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34982.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty-paren forward declaration of something is
// c-note: dropped and the definition is placed before main.
extern "C" {
    fn abort() -> void;
}
fn something(i: i32) -> void {
    if (i != -1) {
        abort();
    }
}
fn main() -> i32 {
    something(-1);
    return 0;
}
