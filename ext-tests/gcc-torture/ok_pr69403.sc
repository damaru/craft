// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69403.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) dropped; (a != (a & c)) is
// c-note: materialised as 0/1 before the | operation.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn fn1() -> i32 {
    unsafe {
        var e1: i32 = if (a != (a & c)) { 1 } else { 0 };
        var cond: i32 = b | e1;
        if (cond == 1) {
            abort();
        }
        return 0;
    }
}
fn main() -> i32 {
    unsafe {
        a = 5;
        c = 1;
        b = 6;
        return fn1();
    }
}
