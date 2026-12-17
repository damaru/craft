// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr22237-1.c
// tags: portable c89 needs-libc
// c-note: builtins harness test translated standalone: main_test stays a
// c-note: plain fn and no main is invented (the GCC harness links
// c-note: foo.c + foo-lib.c + lib/main.c; check mode does not model the
// c-note: builtin-expansion inspection). The anonymous structs inside
// c-note: union u are flattened to named structs SD/SE. The file-scope
// c-note: pointers p/q are null-initialised and assigned inside unsafe
// c-note: at the start of main_test (item-level borrowing of the var
// c-note: globals v/v0 is not available); rp/rq/pq/qp read them inside
// c-note: unsafe. Struct assignment *p = o.inner goes through a copied
// c-note: pointer inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct s { a: [256]c_uchar }
struct SD { b: s, c: i32 }
struct SE { c: i32, b: s }
union u { d: SD, e: SE }
struct outers { inner: s }
var v: u = u { d: SD { b: s { a: [0, ..] }, c: 0 } };
var v0: u = u { d: SD { b: s { a: [0, ..] }, c: 0 } };
var p: ptr s = null;
var q: ptr s = null;
fn rp() -> s {
    var pp: ptr s = null;
    var rv: s = s { a: [0, ..] };
    unsafe {
        pp = p;
        rv = *pp;
    }
    return rv;
}
fn rq() -> s {
    var qq: ptr s = null;
    var rv: s = s { a: [0, ..] };
    unsafe {
        qq = q;
        rv = *qq;
    }
    return rv;
}
fn pq() -> void {
    var ov: outers = outers { inner: rq() };
    var pp: ptr s = null;
    unsafe {
        pp = p;
        *pp = ov.inner;
    }
}
fn qp() -> void {
    var ov: outers = outers { inner: rp() };
    var qq: ptr s = null;
    unsafe {
        qq = q;
        *qq = ov.inner;
    }
}
fn init(sp: ptr s) -> void {
    var spp: ptr s = sp;
    for (var i: usize = 0; i < 256; i += 1) {
        unsafe { (*spp).a[i] = i as c_uchar; }
    }
}
fn check(sp: ptr s) -> void {
    var spp: ptr s = sp;
    for (var i: usize = 0; i < 256; i += 1) {
        var bv: c_uchar = 0;
        unsafe { bv = (*spp).a[i]; }
        if (bv != (i as c_uchar)) { abort(); }
    }
}
fn main_test() -> void {
    unsafe {
        p = (&(*(&v)).d.b) as ptr s;
        q = (&(*(&v)).e.b) as ptr s;
        v = v0;
    }
    var pp: ptr s = null;
    var qq: ptr s = null;
    unsafe {
        pp = p;
        qq = q;
    }
    init(pp);
    qp();
    check(qq);
    unsafe { v = v0; }
    init(qq);
    pq();
    check(pp);
    exit(0);
}
