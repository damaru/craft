// source: refs/tinycc/tests/tests2/108_constructor.c
// tags: portable c89 needs-libc gcc-ext
// run: constructor
// run: main
// run: destructor
// c-note: The constructor/destructor attributes have no SafeC
// c-note: spelling; testc/testd are called explicitly at the start
// c-note: and end of main, preserving the output order. write is an
// c-note: extern "C" decl (unistd.h is not in the cinclude set).
extern "C" {
    fn write(fd: c_int, buf: ptr const c_char, len: c_int) -> c_int;
}
fn testc() -> void {
    write(1 as c_int, "constructor\n", 12 as c_int);
}
fn testd() -> void {
    write(1 as c_int, "destructor\n", 11 as c_int);
}
fn main() -> i32 {
    testc();
    write(1 as c_int, "main\n", 5 as c_int);
    testd();
    return 0;
}
