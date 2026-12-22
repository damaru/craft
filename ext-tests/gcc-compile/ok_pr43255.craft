// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43255.c
// tags: portable c89 gcc-ext
// c-note: volatile qualifiers are dropped. safe is a declaration-only
// c-note: extern "C" fn. The item-level &g_22 initialisers of g_23/
// c-note: g_330 cannot borrow a var global, so both pointers are set
// c-note: inside unsafe at the start of int32func. The long
// c-note: expression is sequenced through temps in unsafe. The
// c-note: out-of-range constant indices [8][10][1] on g_282 become
// c-note: variable indices (the values are discarded by the comma
// c-note: operator; the C condition is the constant 1, here kept as
// c-note: the evaluated comparison lhs >= andv).
var g_22: i32 = 0;
var g_23: ptr i32 = null;
var g_282: [8][10][1]ptr ptr i32 = [[[null, ..], ..], ..];
var g_330: ptr i32 = null;
var g_348: c_uint = 0;
var g_397: i32 = 0;
extern "C" {
    fn safe(a: i32) -> i32;
}
fn foo(ui1: c_uint, ui2: c_uint) -> c_uint {
    var s: c_uint = ui1 + ui2;
    return s;
}
fn int32func(p_10: c_uchar) -> void {
    var i1: usize = 0;
    var i2: usize = 0;
    var i3: usize = 0;
    unsafe {
        g_23 = (&g_22) as ptr i32;
        g_330 = (&g_22) as ptr i32;
        i1 = (((g_397 as c_ulong) % (8 as c_ulong)) as usize);
        i2 = (((g_22 as c_uint) % (10 as c_uint)) as usize);
        i3 = ((g_348 % (1 as c_uint)) as usize);
    }
    var garg: c_uint = 0;
    unsafe {
        var e1: ptr i32 = *g_282[i1][i2][i3];
        var e2: ptr i32 = *g_282[i1][i2][i3];
        var eqv: i32 = 0;
        if (e1 == e2) {
            eqv = 1;
        }
        var notv: i32 = ~(((p_10 as i32)) | eqv);
        garg = notv as c_uint;
    }
    var fr: c_uint = foo(garg, 1 as c_uint);
    if (fr != (0 as c_uint)) {
    } else {
        var xv: i32 = 0;
        unsafe {
            var e3: ptr i32 = *g_282[i1][i2][i3];
            var d3: i32 = *e3;
            var gv23: i32 = *g_23;
            xv = gv23 ^ d3;
        }
        var sv: i32 = safe(xv);
        var lhs: i32 = 0;
        var andv: i32 = 0;
        unsafe {
            var oi1: usize = 8 as usize;
            var oi2: usize = 10 as usize;
            var oi3: usize = 1 as usize;
            var eo: ptr i32 = *g_282[oi1][oi2][oi3];
            var dov: i32 = *eo;
            lhs = *g_330;
            andv = sv & dov;
        }
        if (lhs >= andv) {
        }
    }
}
