// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990127-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the -mpc64 dg-option is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn fpEq(x: f64, y: f64) -> void {
    if (x != y) {
        abort();
    }
}
fn fpTest(x: f64, y: f64) -> void {
    var result1: f64 = (35.7 * 100.0) / 45.0;
    var result2: f64 = (x * 100.0) / y;
    fpEq(result1, result2);
}
fn main() -> i32 {
    fpTest(35.7, 45.0);
    exit(0);
    return 0;
}
