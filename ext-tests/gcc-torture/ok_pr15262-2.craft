// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr15262-2.c
// tags: portable c89 needs-libc
// c-note: pointer parameter writes go through copied local pointers
// c-note: inside unsafe (a parameter binding cannot be a dereference
// c-note: target). The file-scope var X and the address of X are
// c-note: handled inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct A { t: i32, i: i32 }
struct B { p: ptr i32, b: f32 }
var xg: f32 = 0.0;
fn foo(bv: B, q: ptr A, h: ptr f32) -> i32 {
    var bp: ptr i32 = bv.p;
    var qp: ptr A = q;
    var hp: ptr f32 = h;
    unsafe {
        xg += *hp;
        *bp = 3;
        (*qp).t = 2;
        return *bp;
    }
}
fn main() -> i32 {
    var av: A = A { t: 0, i: 0 };
    var bv: B = B { p: null, b: 0.0 };
    unsafe {
        bv.p = (&av.t) as ptr i32;
    }
    var xp: ptr f32 = null;
    unsafe { xp = (&xg) as ptr f32; }
    if (foo(bv, (&av) as ptr A, xp) == 3) { abort(); }
    return 0;
}
