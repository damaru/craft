// source: refs/tinycc/tests/tests2/128_run_atexit.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// exit: 1
// run: [test_128_return]
// run: startup5
// run: cleanup5
// run: 1 cleanup4
// run: 1 cleanup3
// run: cleanup2
// run: cleanup1
// run: [returns 1]
// run:
// run: [test_128_exit]
// run: startup5
// run: cleanup5
// run: 2 cleanup4
// run: 2 cleanup3
// run: cleanup2
// run: cleanup1
// run: [returns 2]
// c-note: The test_128_return branch is chosen (the test_128_exit branch
// c-note: is dropped; a single main cannot hold both). The
// c-note: constructor/destructor attributes are spelled as explicit
// c-note: startup5/cleanup5 calls at main entry and just before the
// c-note: return, preserving the order (cleanup5 prints before the
// c-note: atexit/on_exit handlers run at exit). atexit/on_exit are
// c-note: extern "C" decls (not in cinclude stdlib.h); the string
// c-note: args are named str consts passed via raw_ptr for static
// c-note: lifetime. fflush(stdout) becomes fflush(null).
use io = cinclude("stdio.h");
extern "C" {
    fn atexit(f: () -> void) -> c_int;
    fn on_exit(f: (c_int, ptr void) -> void, arg: ptr void) -> c_int;
}
const cleanup3_arg: str = "cleanup3";
const cleanup4_arg: str = "cleanup4";
fn startup5() -> void {
    io.printf("startup5\n");
}
fn cleanup1() -> void {
    io.printf("cleanup1\n");
    io.fflush(null);
}
fn cleanup2() -> void {
    io.printf("cleanup2\n");
}
fn cleanup3(ret: c_int, arg: ptr void) -> void {
    unsafe {
        io.printf("%d %s\n", ret, arg as ptr const c_char);
    }
}
fn cleanup4(ret: c_int, arg: ptr void) -> void {
    unsafe {
        io.printf("%d %s\n", ret, arg as ptr const c_char);
    }
}
fn cleanup5() -> void {
    io.printf("cleanup5\n");
}
fn testrun() -> void {
    atexit(cleanup1);
    atexit(cleanup2);
    unsafe {
        on_exit(cleanup3, raw_ptr(cleanup3_arg) as ptr void);
        on_exit(cleanup4, raw_ptr(cleanup4_arg) as ptr void);
    }
}
fn main() -> i32 {
    startup5();
    testrun();
    cleanup5();
    return 1;
}
