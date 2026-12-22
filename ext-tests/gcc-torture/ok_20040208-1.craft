// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040208-1.c
// tags: portable c99 needs-libc
// c-note: long double maps to f64; the hex-float constants 0x1.0p-500L,
// c-note: 0x1.0p-522L and 0x1.0p-1022L become the nearest f64 decimal
// c-note: literals 2^-500, 2^-522 and 2^-1022 (all exact powers of two).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: f64 = 3.054936363499605e-151;
    x *= 7.283535870312702e-158;
    if (x != 2.2250738585072014e-308) {
        abort();
    }
    exit(0);
    return 0;
}
