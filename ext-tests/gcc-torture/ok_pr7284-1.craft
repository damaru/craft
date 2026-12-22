// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr7284-1.c
// tags: portable c89 needs-libc
// c-note: volatile is dropped on the global x.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var x: i32 = 128;
fn f(n: i32) -> i32 {
    return ((n << 24) / (1 << 23));
}
fn main() -> i32 {
    unsafe {
        if (f(x) != (0 - 256)) {
            abort();
        }
        exit(0);
        return 0;
    }
}
