// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr57108.c
// tags: portable c89 gcc-ext
// c-note: the __noreturn__ attribute on __assert_func is dropped.
// c-note: sizeof(int) is spelled sizeof(i32) with the result cast
// c-note: to i32 for the division. The (void)0 ternaries become
// c-note: ifs calling __assert_func.
extern "C" {
    fn __assert_func() -> void;
}
fn ATATransfer(num: i32, buffer: i32) -> void {
    var wordCount: i32 = 0;
    while (num > 0) {
        wordCount = (num * 512) / (sizeof(i32) as i32);
        if ((buffer & 63) != 0) {
            __assert_func();
        }
        if ((wordCount & 31) != 0) {
            __assert_func();
        }
    }
}
