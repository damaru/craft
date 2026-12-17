// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120615-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone dropped.
extern "C" {
    fn abort() -> void;
}
fn test1(i: i32) -> void {
    if (i == 12) {
        return;
    }
    if (i != 17) {
        if (i == 15) {
            return;
        }
        abort();
    }
    return;
}
fn main() -> i32 {
    test1(15);
    return 0;
}
