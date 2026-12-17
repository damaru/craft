// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960302-1.c
// tags: portable c89 needs-libc
// c-note: switch becomes match; reading the a global is in unsafe.
var a: c_long = 1;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo() -> i32 {
    var v: c_long = 0;
    unsafe {
        v = a % 2 % 2 % 2 % 2 % 2 % 2 % 2 % 2;
    }
    match (v) {
        0 => { return 0; }
        1 => { return 1; }
        default => { return -1; }
    }
}
fn main() -> i32 {
    if (foo() != 1) {
        abort();
    }
    exit(0);
    return 0;
}
