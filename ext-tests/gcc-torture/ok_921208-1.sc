// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921208-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: f64) -> f64 {
    return x * x;
}
fn Int(fp: (f64) -> f64, a: f64) -> f64 {
    return fp(a);
}
fn main() -> i32 {
    if (Int(f, 2.0) != 4.0) {
        abort();
    }
    exit(0);
    return 0;
}
