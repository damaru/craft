// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr55750.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) is dropped. The signed
// c-note: 1-bit and 7-bit bit-fields are plain i32 fields whose every
// c-note: store goes through wrap_m/wrap_n, which mask and sign-extend
// c-note: to the field width, preserving the wrap values the test
// c-note: checks. Global arr/garr accesses are inside unsafe.
struct S_s { m: i32, n: i32 }
var garr: [2]S_s = [S_s { m: 0, n: 0 }, S_s { m: 0, n: 0 }];
extern "C" {
    fn abort() -> void;
}
fn wrap_m(v: i32) -> i32 {
    var r: i32 = v & 1;
    if (r >= 1) {
        return r - 2;
    }
    return r;
}
fn wrap_n(v: i32) -> i32 {
    var r: i32 = v & 127;
    if (r >= 64) {
        return r - 128;
    }
    return r;
}
fn foo(i: c_uint) -> void {
    unsafe {
        var cur: i32 = garr[i as usize].n;
        garr[i as usize].n = wrap_n(cur + 1);
    }
}
fn main() -> i32 {
    unsafe {
        garr[0].m = wrap_m(-1);
        garr[0].n = wrap_n((1 << 6) - 1);
        garr[1].m = wrap_m(0);
        garr[1].n = wrap_n(-1);
    }
    foo(0 as c_uint);
    foo(1 as c_uint);
    var m0: i32 = 0;
    var n0: i32 = 0;
    var m1: i32 = 0;
    var n1: i32 = 0;
    unsafe {
        m0 = garr[0].m;
        n0 = garr[0].n;
        m1 = garr[1].m;
        n1 = garr[1].n;
    }
    if (m0 != -1 || n0 != (-(1 << 6)) || m1 != 0 || n1 != 0) {
        abort();
    }
    return 0;
}
