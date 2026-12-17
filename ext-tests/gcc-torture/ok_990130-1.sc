// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990130-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty inline asm in foo is dropped; its operand
// c-note: *bar() evaluation becomes a plain bar() call (the
// c-note: dereferenced result was discarded, and bar's count increment
// c-note: is the observable effect); global accesses are in unsafe.
var count: i32 = 0;
var dummy: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bar() -> ptr i32 {
    unsafe {
        count += 1;
        return (&dummy) as ptr i32;
    }
}
fn foo() -> void {
    bar();
}
fn main() -> i32 {
    var cnt: i32 = 0;
    foo();
    unsafe {
        cnt = count;
    }
    if (cnt != 1) {
        abort();
    }
    exit(0);
    return 0;
}
