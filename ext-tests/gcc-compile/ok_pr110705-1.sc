// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110705-1.c
// tags: portable c89
// c-note: struct/union tag names get _s/_u suffixes. Var globals are
// c-note: read and written inside unsafe; union field reads likewise.
struct a_s { b: c_long }
union d_u { b: a_s, e: i32 }
var v: d_u = d_u { e: 0 };
var c: c_long = 0;
var f: i32 = 0;
fn g(h: d_u, i: c_long) -> void {
    while (true) {
        var cc: c_long = 0;
        unsafe {
            cc = c;
        }
        match (cc) {
            4 => {
                var he: i32 = 0;
                unsafe {
                    he = h.e;
                }
                if (he != 0) {
                    unsafe {
                        c = 4;
                    }
                }
            }
            default => { }
        }
    }
}
fn j(h: ptr d_u) -> void {
    var fv: i32 = 0;
    unsafe {
        fv = f;
    }
    if (fv != 0) {
        var hv: d_u = d_u { e: 0 };
        var hb: c_long = 0;
        unsafe {
            hv = *h;
            hb = hv.b.b;
        }
        g(hv, hb);
    }
}
fn k() -> void {
    var h: ptr d_u = null;
    unsafe {
        h = (&v) as ptr d_u;
    }
    j(h);
}
