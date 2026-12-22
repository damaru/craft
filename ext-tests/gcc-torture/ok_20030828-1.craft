// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030828-1.c
// tags: portable c89 needs-libc
// c-note: global pointer p is read through *p in bar inside unsafe; main
// c-note: borrows local i into global p inside unsafe.
var p: ptr const i32 = null;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn bar() -> i32 {
    unsafe {
        return *p + 1;
    }
}
fn main() -> i32 {
    const i: i32 = 5;
    unsafe {
        p = (&i) as ptr const i32;
    }
    if (bar() != 6) {
        abort();
    }
    exit(0);
    return 0;
}
