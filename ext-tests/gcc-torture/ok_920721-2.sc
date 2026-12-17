// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920721-2.c
// tags: portable c99 needs-libc
// c-note: The C99 VLA double x[n] with n = 2 is spelled as a concrete
// c-note: [2]f64 array; the test only declares it.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f() -> void {}
fn main() -> i32 {
    var x: [2]f64 = [0.0, ..];
    exit(0);
    return 0;
}
