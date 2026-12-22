// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/tstdi-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: K&R definitions become typed fns taking c_longlong; TRUE/FALSE
// c-note: become i32 consts 13/140. The extreme long long literals
// c-note: 0x8000.../0x7fff... are supplied by a u64 wrapper fn because
// c-note: raw literals above i32 range are rejected; w64 casts the
// c-note: unsigned bits back to c_longlong.
const FALSEV: i32 = 140;
const TRUEV: i32 = 13;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn w64(x: u64) -> c_longlong {
    return x as c_longlong;
}
fn feq(x: c_longlong) -> i32 {
    if (x == (0 as c_longlong)) { return TRUEV; }
    return FALSEV;
}
fn fne(x: c_longlong) -> i32 {
    if (x != (0 as c_longlong)) { return TRUEV; }
    return FALSEV;
}
fn flt(x: c_longlong) -> i32 {
    if (x < (0 as c_longlong)) { return TRUEV; }
    return FALSEV;
}
fn fge(x: c_longlong) -> i32 {
    if (x >= (0 as c_longlong)) { return TRUEV; }
    return FALSEV;
}
fn fgt(x: c_longlong) -> i32 {
    if (x > (0 as c_longlong)) { return TRUEV; }
    return FALSEV;
}
fn fle(x: c_longlong) -> i32 {
    if (x <= (0 as c_longlong)) { return TRUEV; }
    return FALSEV;
}
fn main() -> i32 {
    var mn: c_longlong = w64(0x8000000000000000);
    var mn1: c_longlong = w64(0x8000000000000001);
    var mx: c_longlong = w64(0x7fffffffffffffff);
    if (feq(0 as c_longlong) != TRUEV) { abort(); }
    if (feq((0 as c_longlong) - (1 as c_longlong)) != FALSEV) { abort(); }
    if (feq(mn) != FALSEV) { abort(); }
    if (feq(mn1) != FALSEV) { abort(); }
    if (feq(1 as c_longlong) != FALSEV) { abort(); }
    if (feq(mx) != FALSEV) { abort(); }
    if (fne(0 as c_longlong) != FALSEV) { abort(); }
    if (fne((0 as c_longlong) - (1 as c_longlong)) != TRUEV) { abort(); }
    if (fne(mn) != TRUEV) { abort(); }
    if (fne(mn1) != TRUEV) { abort(); }
    if (fne(1 as c_longlong) != TRUEV) { abort(); }
    if (fne(mx) != TRUEV) { abort(); }
    if (flt(0 as c_longlong) != FALSEV) { abort(); }
    if (flt((0 as c_longlong) - (1 as c_longlong)) != TRUEV) { abort(); }
    if (flt(mn) != TRUEV) { abort(); }
    if (flt(mn1) != TRUEV) { abort(); }
    if (flt(1 as c_longlong) != FALSEV) { abort(); }
    if (flt(mx) != FALSEV) { abort(); }
    if (fge(0 as c_longlong) != TRUEV) { abort(); }
    if (fge((0 as c_longlong) - (1 as c_longlong)) != FALSEV) { abort(); }
    if (fge(mn) != FALSEV) { abort(); }
    if (fge(mn1) != FALSEV) { abort(); }
    if (fge(1 as c_longlong) != TRUEV) { abort(); }
    if (fge(mx) != FALSEV) { abort(); }
    if (fgt(0 as c_longlong) != FALSEV) { abort(); }
    if (fgt((0 as c_longlong) - (1 as c_longlong)) != FALSEV) { abort(); }
    if (fgt(mn) != FALSEV) { abort(); }
    if (fgt(mn1) != FALSEV) { abort(); }
    if (fgt(1 as c_longlong) != TRUEV) { abort(); }
    if (fgt(mx) != FALSEV) { abort(); }
    if (fle(0 as c_longlong) != TRUEV) { abort(); }
    if (fle((0 as c_longlong) - (1 as c_longlong)) != TRUEV) { abort(); }
    if (fle(mn) != TRUEV) { abort(); }
    if (fle(mn1) != TRUEV) { abort(); }
    if (fle(1 as c_longlong) != FALSEV) { abort(); }
    if (fle(mx) != FALSEV) { abort(); }
    exit(0);
    return 0;
}
