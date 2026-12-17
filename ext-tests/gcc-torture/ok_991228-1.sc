// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991228-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __extension__ and the anonymous unions become the named union
// c-note: end_union; signbit is renamed sign_bit; the MSW macro
// c-note: (*(int*)&endianness_test) is sequenced inside unsafe as a
// c_longlong-to-i32 pointer cast and dereference; union field reads are
// c-note: inside unsafe.
union end_union { d: f64, i: [2]i32 }
var u: end_union = end_union { d: -0.25 };
var endianness_test: c_longlong = 1;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn sign_bit(x: f64) -> i32 {
    var lu: end_union = end_union { d: x };
    var msw: i32 = 0;
    var r: i32 = 0;
    unsafe {
        var p: ptr c_longlong = (&endianness_test) as ptr c_longlong;
        var q: ptr i32 = p as ptr i32;
        msw = *q;
        r = (lu.i[msw] < 0) as i32;
    }
    return r;
}
fn main() -> i32 {
    var msw: i32 = 0;
    var si: i32 = 0;
    unsafe {
        var p: ptr c_longlong = (&endianness_test) as ptr c_longlong;
        var q: ptr i32 = p as ptr i32;
        msw = *q;
        si = u.i[msw];
    }
    if ((2 as usize) * sizeof(i32) != sizeof(f64) || si >= 0) {
        exit(0);
    }
    if (sign_bit(-0.25) == 0) {
        abort();
    }
    exit(0);
    return 0;
}
