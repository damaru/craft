// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20190901-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the #if on __SIZEOF_INT__ resolves to the unsigned int branch;
// c-note: that typedef is not needed after the rewrite. The bit-field
// c-note: union member s (sig/exp/manh/manl) is rewritten as integer
// c-note: exponent bits in a c_ulonglong union member: exp 2047 at bit
// c-note: 52 with zero mantissa and sign is the infinity bit pattern;
// c-note: union writes/reads are in unsafe; attribute dropped.
extern "C" {
    fn abort() -> void;
}
union UBits { u: u64, d: f64 }
fn tests_infinity_d() -> f64 {
    var x: UBits = UBits { u: 0 };
    unsafe {
        x.u = (2047 as u64) << (52 as u64);
        return x.d;
    }
}
fn main() -> i32 {
    var x: f64 = tests_infinity_d();
    if (x == 0.0) {
        abort();
    }
    return 0;
}
