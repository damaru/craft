// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040214-2.c
// tags: portable c89
// c-note: void* params of foo/foo2 spelled as ptr xdef (all call sites
// c-note: pass xdef* already); the qwe and xpp arguments are cast to
// c-note: ptr xdef inside unsafe. K&R-style b() declaration: the calls
// c-note: b(xp) with an xdef* argument go to extern b_any, while the
// c-note: definition b(xpp) keeps the xdef** signature. xp->field
// c-note: spelled (*xp).field inside unsafe.
struct xdef {
    xtyp: c_char,
    next: ptr xdef,
    y: i32
}
extern "C" {
    fn b_any(p: ptr xdef) -> void;
    fn foo(p: ptr xdef) -> ptr xdef;
    fn foo2(a: ptr xdef, b: ptr xdef) -> ptr xdef;
}
var qwe: ptr void = null;
fn c_fn(xp: ptr xdef) -> void {
    b_any(xp);
}
fn a_fn(xpp: ptr ptr xdef) -> void {
    var xp: ptr xdef = null;
    unsafe {
        xp = *xpp;
    }
    foo(xp);
    var qw: ptr xdef = null;
    unsafe {
        qw = (qwe as ptr xdef);
        xp = foo2(xp, qw);
    }
    var nx: ptr xdef = null;
    unsafe {
        nx = (*xp).next;
    }
    b_any(nx);
    foo(xp);
    var yv: i32 = 0;
    unsafe {
        yv = (*xp).y;
    }
    if (yv != 0) {
        foo(xp);
        if (xp != null) {
            var p: ptr xdef = null;
            unsafe {
                p = foo2(xp, qw);
            }
            foo2(xp, p);
            unsafe {
                xp = foo(p);
            }
        } else {
            var fv: ptr xdef = null;
            var xv: ptr xdef = null;
            unsafe {
                fv = foo(*xpp);
                xv = *xpp;
            }
            foo2(fv, xv);
        }
    }
    unsafe {
        var xppv: ptr xdef = (xpp as ptr xdef);
        *xpp = foo2(xppv, qw);
    }
}
fn b(xpp: ptr ptr xdef) -> void {
    var xp: ptr xdef = null;
    unsafe {
        xp = *xpp;
    }
    if (xp == null) {
        return;
    }
    var xt: c_char = 0 as c_char;
    unsafe {
        xt = (*xp).xtyp;
    }
    if (xt == (0 as c_char)) {
        a_fn(xpp);
    }
    c_fn(xp);
}
