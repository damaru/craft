// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr20100-1.c
// tags: portable c89 needs-libc
// c-note: file-scope vars g/p/e are accessed only inside unsafe. The
// c-note: assignment expression g = next_g() in inc_g is sequenced as a
// c-note: store then a return of the stored value. The unused org_g
// c-note: snapshot in get_n (a pure read) is dropped. The short-circuit
// c-note: || chain in main, whose later operands have side effects
// c-note: (get_n), is sequenced as separate abort tests.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var g: c_ushort = 0;
var p: c_ushort = 0;
var e: c_uchar = 0;
fn next_g() -> c_ushort {
    var gv: i32 = 0;
    var ev: i32 = 0;
    unsafe {
        gv = g as i32;
        ev = e as i32;
    }
    if (gv == ev - 1) { return 0; }
    return (gv + 1) as c_ushort;
}
fn curr_p() -> c_ushort {
    var pv: c_ushort = 0;
    unsafe { pv = p; }
    return pv;
}
fn inc_g() -> c_ushort {
    var nv: c_ushort = next_g();
    unsafe { g = nv; }
    return nv;
}
fn curr_g() -> c_ushort {
    var gv: c_ushort = 0;
    unsafe { gv = g; }
    return gv;
}
fn ring_empty() -> c_schar {
    if (curr_p() == curr_g()) { return 1; }
    return 0;
}
fn frob(av: c_ushort, bv: c_ushort) -> c_schar {
    unsafe {
        g = av;
        p = bv;
    }
    inc_g();
    return ring_empty();
}
fn get_n() -> c_ushort {
    var n: c_ushort = 0;
    while (ring_empty() == 0 && n < (5 as c_ushort)) {
        inc_g();
        n = ((n as i32) + 1) as c_ushort;
    }
    return n;
}
fn main() -> i32 {
    unsafe { e = 3 as c_uchar; }
    if (frob(0, 2) != 0) { abort(); }
    var gv: c_ushort = 0;
    var pv: c_ushort = 0;
    var ev: c_uchar = 0;
    unsafe {
        gv = g;
        pv = p;
        ev = e;
    }
    if (gv != 1 || pv != 2 || ev != 3) { abort(); }
    if (get_n() != 1) { abort(); }
    var gv2: c_ushort = 0;
    var pv2: c_ushort = 0;
    unsafe {
        gv2 = g;
        pv2 = p;
    }
    if (gv2 != 2 || pv2 != 2) { abort(); }
    exit(0);
    return 0;
}
