// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/extzvsi.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the __INT_MAX__ branch is taken. The bit-field widths are
// c-note: dropped and the fields are plain c_uint (every value used fits
// c-note: its width). Global x accesses are inside unsafe.
struct Ieee { negative: c_uint, exponent: c_uint, mantissa0: c_uint, mantissa1: c_uint }
var x: Ieee = Ieee { negative: 0 as c_uint, exponent: 0 as c_uint, mantissa0: 0 as c_uint, mantissa1: 0 as c_uint };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo() -> c_uint {
    var exponent: c_uint = 0 as c_uint;
    unsafe {
        exponent = x.exponent;
    }
    if (exponent == (0 as c_uint)) {
        return 1 as c_uint;
    }
    if (exponent > (1 as c_uint)) {
        return 2 as c_uint;
    }
    return 0 as c_uint;
}
fn main() -> i32 {
    unsafe {
        x.exponent = 1 as c_uint;
    }
    if (foo() != (0 as c_uint)) {
        abort();
    }
    return 0;
}
