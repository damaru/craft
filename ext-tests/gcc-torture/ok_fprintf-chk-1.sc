// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/fprintf-chk-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC functions cannot be variadic, so __fprintf_chk (which forwards
// c-note: its arguments through va_list to vfprintf) is concretized: the test
// c-note: macro is expanded by hand at each use with a direct fprintf call
// c-note: plus the should_optimize = 1 assignment its body performed. The
// c-note: optimizing-build abort at its entry is dropped. stdout is a C macro
// c-note: with no SafeC spelling, so it is a null-initialised ptr FILE global
// c-note: read inside unsafe; should_optimize accesses are in unsafe.
extern "C" {
    type FILE;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn abort() -> void;
}
var stdout: ptr FILE = null;
var should_optimize: i32 = 0;
fn main() -> i32 {
    var r: c_int = 0;
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "hello"); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "hello"); should_optimize = 1; }
    if (r != 5) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "hello\n"); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "hello\n"); should_optimize = 1; }
    if (r != 6) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "a"); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "a"); should_optimize = 1; }
    if (r != 1) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, ""); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, ""); should_optimize = 1; }
    if (r != 0) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "%s", "hello"); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%s", "hello"); should_optimize = 1; }
    if (r != 5) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "%s", "hello\n"); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%s", "hello\n"); should_optimize = 1; }
    if (r != 6) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "%s", "a"); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%s", "a"); should_optimize = 1; }
    if (r != 1) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "%s", ""); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%s", ""); should_optimize = 1; }
    if (r != 0) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 1; }
    unsafe { r = fprintf(stdout, "%c", 'x' as c_int); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%c", 'x' as c_int); should_optimize = 1; }
    if (r != 1) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%s\n", "hello\n"); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%s\n", "hello\n"); should_optimize = 1; }
    if (r != 7) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%d\n", 0); should_optimize = 1; }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    unsafe { should_optimize = 0; }
    unsafe { r = fprintf(stdout, "%d\n", 0); should_optimize = 1; }
    if (r != 2) {
        abort();
    }
    unsafe {
        if (should_optimize == 0) {
            abort();
        }
    }
    return 0;
}
