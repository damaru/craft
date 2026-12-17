// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/fprintf-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: The test(ret, args...) macro is expanded by hand at each use.
// c-note: stdout is a C macro with no SafeC spelling, so it is a
// c-note: null-initialised ptr FILE global read inside unsafe.
extern "C" {
    type FILE;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn abort() -> void;
}
var stdout: ptr FILE = null;
fn main() -> i32 {
    var r: c_int = 0;
    unsafe { r = fprintf(stdout, "hello"); }
    unsafe { r = fprintf(stdout, "hello"); }
    if (r != 5) {
        abort();
    }
    unsafe { r = fprintf(stdout, "hello\n"); }
    unsafe { r = fprintf(stdout, "hello\n"); }
    if (r != 6) {
        abort();
    }
    unsafe { r = fprintf(stdout, "a"); }
    unsafe { r = fprintf(stdout, "a"); }
    if (r != 1) {
        abort();
    }
    unsafe { r = fprintf(stdout, ""); }
    unsafe { r = fprintf(stdout, ""); }
    if (r != 0) {
        abort();
    }
    unsafe { r = fprintf(stdout, "%s", "hello"); }
    unsafe { r = fprintf(stdout, "%s", "hello"); }
    if (r != 5) {
        abort();
    }
    unsafe { r = fprintf(stdout, "%s", "hello\n"); }
    unsafe { r = fprintf(stdout, "%s", "hello\n"); }
    if (r != 6) {
        abort();
    }
    unsafe { r = fprintf(stdout, "%s", "a"); }
    unsafe { r = fprintf(stdout, "%s", "a"); }
    if (r != 1) {
        abort();
    }
    unsafe { r = fprintf(stdout, "%s", ""); }
    unsafe { r = fprintf(stdout, "%s", ""); }
    if (r != 0) {
        abort();
    }
    unsafe { r = fprintf(stdout, "%c", 'x' as c_int); }
    unsafe { r = fprintf(stdout, "%c", 'x' as c_int); }
    if (r != 1) {
        abort();
    }
    unsafe { r = fprintf(stdout, "%s\n", "hello\n"); }
    unsafe { r = fprintf(stdout, "%s\n", "hello\n"); }
    if (r != 7) {
        abort();
    }
    unsafe { r = fprintf(stdout, "%d\n", 0); }
    unsafe { r = fprintf(stdout, "%d\n", 0); }
    if (r != 2) {
        abort();
    }
    return 0;
}
