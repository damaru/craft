// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/20000320-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: #if resolved for LP64: __INT_MAX__ 2147483647 and both
// c-note: __LONG_LONG_MAX__/__LONG_MAX__ 9223372036854775807LL make the
// c-note: outer #if false; __LONG_MAX__ != ...ll is false, so ull is
// c-note: unsigned long (c_ulong) and ul is unsigned int (c_uint). The
// c-note: non-ARM branch of the second #if is kept. Union reads/writes and
// c-note: the failed increment are in unsafe; the union globals are
// c-note: zero-initialized through their first field. c_ulong/c_uint
// c-note: literals are limited to the C99 minimum widths by the checker, so
// c-note: u64/u32 wrapper fns u/w supply the 64/32-bit constants.
type ull = c_ulong;
type ul = c_uint;
fn u(x: u64) -> ull {
    return x as ull;
}
fn w(x: u32) -> ul {
    return x as ul;
}
union fl { f: f32, l: ul }
union dl { d: f64, ll: ull }
var uf: fl = fl { f: 0.0 };
var ud: dl = dl { d: 0.0 };
var failed: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn c(d: ull, f: ul) -> void {
    unsafe {
        ud.ll = d;
        uf.f = ud.d as f32;
        if (uf.l != f) {
            failed += 1;
        }
    }
}
fn main() -> i32 {
    if (sizeof(f32) != sizeof(ul) || sizeof(f64) != sizeof(ull)) {
        exit(0);
    }
    c(u(0x3690000000000000), w(0x00000000));
    c(u(0x3690000000000001), w(0x00000001));
    c(u(0x369fffffffffffff), w(0x00000001));
    c(u(0x36A0000000000000), w(0x00000001));
    c(u(0x36A7ffffffffffff), w(0x00000001));
    c(u(0x36A8000000000000), w(0x00000002));
    c(u(0x36Afffffffffffff), w(0x00000002));
    c(u(0x36b0000000000000), w(0x00000002));
    c(u(0x36b0000000000001), w(0x00000002));
    c(u(0x380fffffdfffffff), w(0x007fffff));
    c(u(0x380fffffe0000000), w(0x00800000));
    c(u(0x380fffffe0000001), w(0x00800000));
    c(u(0x380fffffffffffff), w(0x00800000));
    c(u(0x3810000000000000), w(0x00800000));
    c(u(0x3810000000000001), w(0x00800000));
    c(u(0x3810000010000000), w(0x00800000));
    c(u(0x3810000010000001), w(0x00800001));
    c(u(0x381000002fffffff), w(0x00800001));
    c(u(0x3810000030000000), w(0x00800002));
    c(u(0x3810000050000000), w(0x00800002));
    c(u(0x3810000050000001), w(0x00800003));
    unsafe {
        if (failed != 0) {
            abort();
        } else {
            exit(0);
        }
    }
    return 0;
}
