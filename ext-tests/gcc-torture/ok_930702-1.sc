// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930702-1.c
// tags: portable c89 needs-libc
// c-note: K&R fp(a, b) normalized to (f64, i32); the local function
// c-note: pointer f is named fpv; the -fpermissive flag is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn fp(a: f64, b: i32) -> void {
    if (a != 33.0 || b != 11) {
        abort();
    }
}
fn main() -> i32 {
    var fpv: (f64, i32) -> void = fp;
    fp(33.0, 11);
    fpv(33.0, 11);
    exit(0);
    return 0;
}
