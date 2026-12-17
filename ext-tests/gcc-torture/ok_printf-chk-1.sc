// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/printf-chk-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC functions cannot be variadic, so __printf_chk (which
// c-note: forwards its arguments through va_list to vprintf) is
// c-note: concretized: the test macro is expanded by hand at each use
// c-note: with a direct printf call plus the should_optimize = 1
// c-note: assignment its body performed. The optimizing-build abort
// c-note: at its entry is dropped. should_optimize accesses are in
// c-note: unsafe; the volatile qualifier is dropped.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn abort() -> void;
}
var should_optimize: i32 = 0;
fn main() -> i32 {
    var r: c_int = 0 as c_int;
    unsafe { should_optimize = 0; }
    unsafe { r = printf("hello"); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("hello"); should_optimize = 1; }
    if (r != (5 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf("hello\n"); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("hello\n"); should_optimize = 1; }
    if (r != (6 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf("a"); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("a"); should_optimize = 1; }
    if (r != (1 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf(""); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf(""); should_optimize = 1; }
    if (r != (0 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%s", "hello"); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%s", "hello"); should_optimize = 1; }
    if (r != (5 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf("%s", "hello\n"); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%s", "hello\n"); should_optimize = 1; }
    if (r != (6 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf("%s", "a"); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%s", "a"); should_optimize = 1; }
    if (r != (1 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf("%s", ""); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%s", ""); should_optimize = 1; }
    if (r != (0 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf("%c", 'x' as c_int); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%c", 'x' as c_int); should_optimize = 1; }
    if (r != (1 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 1; }
    unsafe { r = printf("%s\n", "hello\n"); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%s\n", "hello\n"); should_optimize = 1; }
    if (r != (7 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%d\n", 0); should_optimize = 1; }
    unsafe { if (should_optimize == 0) { abort(); } }
    unsafe { should_optimize = 0; }
    unsafe { r = printf("%d\n", 0); should_optimize = 1; }
    if (r != (2 as c_int)) {
        abort();
    }
    unsafe { if (should_optimize == 0) { abort(); } }
    return 0;
}
