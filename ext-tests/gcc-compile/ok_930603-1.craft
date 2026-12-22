// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930603-1.c
// tags: portable c89
// c-note: the declarator "union u *s, g();" splits into a var global s
// c-note: and an extern g returning u. Global s accesses and the
// c-note: union field read are inside unsafe.
union u {
    a: ptr u,
    d: f64
}
var s: ptr u = null;
extern "C" {
    fn g() -> u;
}
fn f() -> void {
    var x: u = u { d: 0.0 };
    unsafe {
        x = g();
        var ap: ptr u = x.a;
        s[0] = *ap;
        s[1] = g();
    }
}
