// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921112-1.c
// tags: portable c89 needs-libc
// c-note: Union tag u and inner struct tag are renamed u_union/t_s so
// c-note: they do not collide with the variables. *++x is sequenced
// c-note: (advance, then store). Global union field access and the
// c-note: pointer build are inside unsafe; f receives &xu[0] and
// c-note: writes xu[1], as the decayed C argument did.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct t_s { i1: i32, i2: i32 }
union u_union { t: t_s, d: f64 }
var xu: [2]u_union = [u_union { t: t_s { i1: 0, i2: 0 } }, u_union { t: t_s { i1: 0, i2: 0 } }];
var vg: u_union = u_union { t: t_s { i1: 0, i2: 0 } };
fn f(xp: ptr u_union, vv: u_union) -> void {
    var q: ptr u_union = xp;
    unsafe { q = q + 1; *q = vv; }
}
fn main() -> i32 {
    var xp: ptr u_union = null;
    unsafe {
        xu[1].t.i1 = 0;
        xu[1].t.i2 = 0;
        vg.t.i1 = 1;
        vg.t.i2 = 2;
        xp = (&xu[0]) as ptr u_union;
        f(xp, vg);
        if (xu[1].t.i1 != 1 || xu[1].t.i2 != 2) { abort(); }
    }
    exit(0);
    return 0;
}
