// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960513-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized to typed params; long double
// c-note: maps to f64. d is a var parameter because f assigns to
// c-note: it. The (int) cast of the result is written with as.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(var d: f64, i: i32) -> f64 {
    var e: f64 = 0.0;
    d = -d;
    e = d;
    if (i == 1) {
        d *= 2.0;
    }
    d -= e * d;
    d -= e * d;
    d -= e * d;
    d -= e * d;
    d -= e * d;
    return d;
}
fn main() -> i32 {
    if ((f(2.0, 1) as i32) == 0) {
        abort();
    }
    exit(0);
    return 0;
}
