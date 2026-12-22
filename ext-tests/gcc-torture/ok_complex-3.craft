// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/complex-3.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct ComplexS { r: f32, i: f32 }
fn f(a: f32, b: f32) -> ComplexS {
    var c: ComplexS = ComplexS { r: 0.0 as f32, i: 0.0 as f32 };
    c.r = a;
    c.i = b;
    return c;
}
fn main() -> i32 {
    var z: ComplexS = f(1.0 as f32, 0.0 as f32);
    if (z.r != 1.0 as f32 || z.i != 0.0 as f32) {
        abort();
    }
    exit(0);
    return 0;
}
