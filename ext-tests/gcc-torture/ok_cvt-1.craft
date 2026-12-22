// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/cvt-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the inline attribute on g1 is dropped; the conversions are
// c-note: written with as (g1 does double->long->double->long as in C).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g1(x: f64) -> c_long {
    var t: c_long = x as c_long;
    return (t as f64) as c_long;
}
fn g2(f: f64) -> c_long {
    return f as c_long;
}
fn f(i: c_long) -> f64 {
    if (g1(i as f64) != g2(i as f64)) {
        abort();
    }
    return g2(i as f64) as f64;
}
fn main() -> i32 {
    if (f(123456789 as c_long) != (123456789 as c_long) as f64) {
        abort();
    }
    if (f(123456789 as c_long) != (g2((123456789 as c_long) as f64) as f64)) {
        abort();
    }
    exit(0);
    return 0;
}
