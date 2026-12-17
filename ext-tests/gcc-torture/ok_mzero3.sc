// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/mzero3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the float globals become locals in main. __builtin_memcmp
// c-note: becomes an extern memcmp declaration; sizeof(double) and
// c-note: sizeof(float) are the literals 8 and 4.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn expectd(value: f64, expected: f64) -> void {
    var r: c_int = 0 as c_int;
    unsafe {
        r = memcmp((&value) as ptr const void, (&expected) as ptr const void, 8 as usize);
    }
    if (value != expected || r != (0 as c_int)) {
        abort();
    }
}
fn expectf(value: f32, expected: f32) -> void {
    var r: c_int = 0 as c_int;
    unsafe {
        r = memcmp((&value) as ptr const void, (&expected) as ptr const void, 4 as usize);
    }
    if (value != expected || r != (0 as c_int)) {
        abort();
    }
}
fn negd(v: f64) -> f64 {
    return 0.0 - v;
}
fn negf(v: f32) -> f32 {
    return 0.0 - v;
}
fn main() -> i32 {
    var nzerod: f64 = -0.0;
    var nzerof: f32 = -0.0;
    var zerod: f64 = 0.0;
    var zerof: f32 = 0.0;
    expectd(negd(zerod), nzerod);
    expectf(negf(zerof), nzerof);
    expectd(negd(nzerod), zerod);
    expectf(negf(nzerof), zerof);
    exit(0);
    return 0;
}
