// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/mul-subnormal-single-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: the __INT_MAX__ guard resolves to the else branch on this
// c-note: target (int is 32-bit). sizeof(expected)/sizeof(expected[0])
// c-note: resolves to 3. The expected table is split into u32 arrays
// c-note: because large literals are rejected for c_uint; values are
// c-note: cast at the call. Union accesses are inside unsafe; the ok
// c-note: flag global is written inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Uf { u: c_uint, f: f32 }
var okv: i32 = 1;
var ex1: [3]u32 = [4095, 15, 15];
var ex2: [3]u32 = [0x3f800400, 0x3fc88888, 0x3f844444];
var exr: [3]u32 = [4095, 23, 15];
fn u2f(v: c_uint) -> f32 {
    var u: Uf = Uf { u: 0 as c_uint };
    unsafe {
        u.u = v;
        return u.f;
    }
}
fn f2u(v: f32) -> c_uint {
    var u: Uf = Uf { f: 0.0 };
    unsafe {
        u.f = v;
        return u.u;
    }
}
fn tstmul(ux: c_uint, uy: c_uint, ur: c_uint) -> void {
    var x: f32 = u2f(ux);
    var y: f32 = u2f(uy);
    if (f2u(x * y) != ur) {
        unsafe {
            okv = 0;
        }
    }
}
fn main() -> i32 {
    for (var idx: i32 = 0; idx < 3; idx += 1) {
        var p1: u32 = 0 as u32;
        var p2: u32 = 0 as u32;
        var pr: u32 = 0 as u32;
        unsafe {
            p1 = ex1[idx];
            p2 = ex2[idx];
            pr = exr[idx];
        }
        tstmul(p1 as c_uint, p2 as c_uint, pr as c_uint);
        tstmul(p2 as c_uint, p1 as c_uint, pr as c_uint);
    }
    var okcur: i32 = 0;
    unsafe {
        okcur = okv;
    }
    if (okcur != 1) {
        abort();
    }
    exit(0);
    return 0;
}
