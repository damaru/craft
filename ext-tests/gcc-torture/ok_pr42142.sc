// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42142.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline,noclone)) is dropped.
extern "C" {
    fn abort() -> void;
}
fn sort(L: i32) -> i32 {
    var end_a: [2]i32 = [10, 10];
    var i: i32 = 0;
    var R: i32 = 0;
    while (i < 2) {
        R = end_a[i];
        if (L < R) {
            end_a[i + 1] = 1;
            end_a[i] = 10;
            i += 1;
        } else {
            break;
        }
    }
    return i;
}
fn main() -> i32 {
    if (sort(5) != 1) {
        abort();
    }
    return 0;
}
