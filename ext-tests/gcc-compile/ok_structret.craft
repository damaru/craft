// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/structret.c
// tags: portable c89 needs-libc needs-cpp
// c-note: dg lines dropped; the #ifndef ONLY2/ONLY1 guards
// c-note: keep both halves. K&R definitions are normalized to
// c-note: typed parameters; structret parameters s1/s2 are
// c-note: renamed ps1/ps2 (they would shadow the globals).
// c-note: init/mani/main fall off the end in C where noted
// c-note: with returns added. printf is cinclude stdio.h;
// c-note: global reads/writes are in unsafe.
use io = cinclude("stdio.h");
struct foo_s {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
    doubl: f64
}
var s1_g: foo_s = foo_s {};
var s2_g: foo_s = foo_s {};
fn structret(ps1: foo_s, i1: i32, i2: i32, var ps2: foo_s) -> foo_s {
    if (i1 != i2) {
        if (i1 < i2) {
            return ps1;
        } else {
            return ps2;
        }
    }
    ps2.a = 11;
    ps2.b = 22;
    ps2.c = ps1.c;
    ps2.d = ps1.d;
    return ps2;
}
fn mani(a: i32, b: i32) -> foo_s {
    var g1: foo_s = foo_s {};
    var g2: foo_s = foo_s {};
    unsafe {
        g1 = s1_g;
        g2 = s2_g;
    }
    return structret(g1, a, b, g2);
}
fn init() -> i32 {
    unsafe {
        s1_g.a = 1;
        s1_g.b = 2;
        s1_g.c = 3;
        s1_g.d = 4;
        s1_g.doubl = 3.1415;
        s2_g.a = -1;
        s2_g.b = -2;
        s2_g.c = -3;
        s2_g.d = -4;
        s2_g.doubl = 2.71818;
    }
    return 0;
}
fn main() -> i32 {
    var s: foo_s = foo_s {};
    var ir: i32 = init();
    s = mani(1, 1);
    io.printf("%d, %d, %d, %d : %f\n", s.a, s.b, s.c, s.d, s.doubl);
    var ir2: i32 = init();
    s = mani(2, 1);
    io.printf("%d, %d, %d, %d : %f\n", s.a, s.b, s.c, s.d, s.doubl);
    var ir3: i32 = init();
    s = mani(1, 2);
    io.printf("%d, %d, %d, %d : %f\n", s.a, s.b, s.c, s.d, s.doubl);
    return 0;
}