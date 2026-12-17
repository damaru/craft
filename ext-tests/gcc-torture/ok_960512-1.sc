// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960512-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __complex__ double has no SafeC spelling; it becomes
// c-note: struct Cx { re, im }, conversion from int fills both
// c-note: fields, and the nonzero test is componentwise.
struct Cx { re: f64, im: f64 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> Cx {
    var a: [40]i32 = [0, ..];
    var c: Cx = Cx { re: 0.0, im: 0.0 };
    a[(9 as usize)] = 0;
    c.re = (a[(9 as usize)] as f64);
    c.im = 0.0;
    return c;
}
fn main() -> i32 {
    var c: Cx = Cx { re: 0.0, im: 0.0 };
    c = f();
    if (c.re != 0.0 || c.im != 0.0) {
        abort();
    }
    exit(0);
    return 0;
}
