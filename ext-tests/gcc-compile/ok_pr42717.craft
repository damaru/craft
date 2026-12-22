// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42717.c
// tags: portable c89 gcc-ext
// c-note: the GNU omitted-middle ?: in foo becomes an if returning
// c-note: the condition value itself when nonzero. The gotos and
// c-note: labels are kept inside unsafe (check mode). The discarded
// c-note: ternary (l == &g_34) ? 0 : "" has no effect and is dropped.
// c-note: p_20 is a var parameter (the loops assign to it).
struct S0 {
}
var g_21: c_uchar = 0;
var g_34: S0 = S0 { };
fn foo(si1: c_schar, si2: c_uchar) -> c_schar {
    var a: i32 = (si1 as i32) ^ (si2 as i32);
    var b: i32 = ((-(si2 as i32)) ^ (si2 as i32));
    var cond: i32 = a & b;
    if (cond != 0) {
        return cond as c_schar;
    }
    var diff: i32 = (si1 as i32) - (si2 as i32);
    return diff as c_schar;
}
fn bar(var p_20: c_uchar) -> void {
    var l_22: ptr c_uchar = null;
    var l_23: c_uchar = 0;
    var l: ptr S0 = null;
    unsafe {
        l_22 = (&g_21) as ptr c_uchar;
        l = (&g_34) as ptr S0;
        goto lbl_42;
        while (l_23 != (0 as c_uchar)) {
            for (p_20 = (0 as c_uchar); false; p_20 = foo(p_20 as c_schar, (1 as c_uchar)) as c_uchar) {
            lbl_42:
                {
                }
            }
        lbl_85:
            *l_22 = p_20;
            l_23 = foo(l_23 as c_schar, (1 as c_uchar)) as c_uchar;
        }
        goto lbl_85;
    }
}
