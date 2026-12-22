// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/main.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: harness main kept as written (no main_test body is added);
// c-note: inside_main is defined here as a var global written inside
// c-note: unsafe; the #ifndef __OPTIMIZE__ branch is kept, so
// c-note: link_error (which calls the extern abort) is still defined;
// c-note: main_test is an extern "C" declaration.
extern "C" {
    fn abort() -> void;
    fn main_test() -> void;
}
var inside_main: i32 = 0;
fn main() -> i32 {
    unsafe {
        inside_main = 1;
    }
    main_test();
    unsafe {
        inside_main = 0;
    }
    return 0;
}
fn link_error() -> void {
    abort();
}
