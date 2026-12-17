// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22493-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: INT_MIN is composed as 0 - 2147483647 - 1 (a literal above
// c-note: i32 max is E313). The -fwrapv dg option is dropped: SafeC
// c-note: integer negation wraps, so -INT_MIN stays negative as the
// c-note: test expects. main's unused argc/argv parameters are dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(var i: i32) -> void {
    if (i > 0) {
        abort();
    }
    i = -i;
    if (i < 0) {
        return;
    }
    abort();
}
fn main() -> i32 {
    var m: i32 = 0 - 2147483647 - 1;
    f(m);
    exit(0);
    return 0;
}
