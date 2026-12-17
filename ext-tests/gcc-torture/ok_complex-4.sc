// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/complex-4.c
// tags: portable c99 needs-libc gcc-ext
// c-note: (__complex__ double) constants become CxD values and complex
// c-note: equality is componentwise; 0.0 and -0.0 compare equal.
struct CxD { re: f64, im: f64 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: CxD = CxD { re: 0.0, im: 0.0 };
    var b: CxD = CxD { re: -0.0, im: 0.0 };
    if (a.re != b.re || a.im != b.im) {
        abort();
    }
    if (0.0 != -0.0) {
        abort();
    }
    exit(0);
    return 0;
}
