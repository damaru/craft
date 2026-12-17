// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010723-1.c
// tags: portable c89 needs-libc
// c-note: the function named test is renamed test_loop because test is a
// c-note: SafeC keyword; the comma-separated for init is split.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn test_loop() -> i32 {
    var biv: i32 = 0;
    var giv: i32 = 0;
    for (; giv != 8; biv += 1) {
        giv = biv * 8;
    }
    return giv;
}

fn main() -> i32 {
    if test_loop() != 8 {
        abort();
    }
    exit(0);
    return 0;
}
