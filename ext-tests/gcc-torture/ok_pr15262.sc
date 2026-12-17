// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr15262.c
// tags: portable c89 needs-libc
// c-note: the parameter named str is renamed str_v (prelude name); its
// c-note: reassignment goes through a local copy, since value parameters
// c-note: are immutable. Pointer field accesses go through a copied
// c-note: pointer parameter inside unsafe; &locp->i is (&(*locp).i).
extern "C" {
    fn abort() -> void;
}
struct A { t: i32, i: i32 }
fn bar(p: ptr f32) -> void {
    var pp: ptr f32 = p;
    unsafe { *pp = 5.2; }
}
fn foo(locp: ptr A, i: i32, str_v: i32) -> i32 {
    var lp: ptr A = locp;
    var strl: i32 = str_v;
    var f: f32 = 0.0;
    var g: f32 = 0.0;
    var p: ptr f32 = null;
    if (i != 0) { p = (&g) as ptr f32; } else { p = (&f) as ptr f32; }
    bar(p);
    var pv: f32 = 0.0;
    unsafe {
        pv = *p;
        if (pv > 0.0) { strl = 1; }
    }
    var t355: i32 = 0;
    unsafe {
        t355 = (*lp).i;
        var t356: ptr i32 = (&(*lp).i) as ptr i32;
        *t356 = strl;
        t355 = (*lp).i;
    }
    return t355;
}
fn main() -> i32 {
    var loc: A = A { t: 0, i: 2 };
    var strv: i32 = foo((&loc) as ptr A, 10, 3);
    if (strv != 1) { abort(); }
    return 0;
}
