// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030203-1.c
// tags: portable c89 needs-libc
// c-note: C prototype of f dropped.
extern "C" {
    fn abort() diverges;
}
fn f(i: i32) -> void {
}
fn do_layer3(single: i32) -> i32 {
    var stereo1: i32 = 0;
    if (single >= 0) {
        stereo1 = 1;
    } else {
        stereo1 = 2;
    }
    f(single);
    return stereo1;
}
fn main() -> i32 {
    if (do_layer3(-1) != 2) {
        abort();
    }
    return 0;
}
