// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20181114-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_signbit is rewritten as the libm signbit function
// c-note: declared by hand (not in the cinclude math table). Falling
// c-note: off the end (implicit int result) becomes return 0.
extern "C" {
    fn signbit(x: f64) -> c_int;
}
fn _vfprintf_r(fp: f64) -> i32 {
    if (signbit(fp) != 0) {
        return '-' as i32;
    }
    return 0;
}
