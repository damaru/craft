// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr27671-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline/noreturn attributes are dropped. C foo falls
// c-note: off the end without returning (its result is unused); SafeC
// c-note: needs a value, so it returns 0.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(a: i32, b: i32) -> i32 {
    var c: i32 = a ^ b;
    if (c == a) {
        abort();
    }
    return 0;
}
fn main() -> i32 {
    foo(0, 1);
    exit(0);
    return 0;
}
