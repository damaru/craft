// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/951003-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(i: i32) -> i32 {
    return 12;
}
fn g() -> i32 {
    return 0;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 32; i += 1) {
        var s: i32 = f(i);
        if (i == g()) {
            s = 42;
        }
        if (i == 0 || s == 12) {
        } else {
            abort();
        }
    }
    exit(0);
    return 0;
}
