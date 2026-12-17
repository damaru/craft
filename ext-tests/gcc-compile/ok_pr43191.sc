// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43191.c
// tags: portable c89
// c-note: dg int32plus line dropped. Bit-fields become plain c_uint
// c-note: fields (widths 27/1 and the zero-width field are not
// c-note: preserved as layout; no layout is observed here). The
// c-note: brace-elided scalar 16143586 becomes an explicit field
// c-note: store after zero-initialisation. g_34's item-level &g_35
// c-note: initialiser cannot borrow a var global, so g_34 is set to
// c-note: &g_35 inside unsafe at the use site in func_70.
struct S0 {
}
struct S1 {
    f0: c_uint
}
struct S2 {
    f2: c_uint
}
var g_4: [1][8][3][1][1][1]c_uchar = [[[[[[0, ..]]], ..], ..]];
var g_17: ptr c_uchar = null;
var g_16: [1][10][7]ptr ptr c_uchar = [[[null, ..], ..]];
var g_35: S2 = S2 { f2: 0 };
var g_34: ptr S2 = null;
fn func_86(p_87: c_uchar, p_89: ptr ptr S2) -> S1 {
    var l_92: [6][8][1][1]S1 = [[[[S1 { f0: 0 }, ..]], ..], ..];
    l_92[0][0][0][0].f0 = (16143586 as i32) as c_uint;
    return l_92[0][0][0][0];
}
fn func_28(p_30: S1, p_32: S1) -> void {
}
fn func_70(p_72: c_uchar) -> void {
    var l_93: ptr ptr c_uchar = null;
    var l_94: ptr ptr S2 = null;
    var l_97: ptr ptr c_uchar = null;
    var np: ptr ptr S2 = null;
    var g34p: ptr ptr S2 = null;
    unsafe {
        l_93 = (&g_17) as ptr ptr c_uchar;
        l_97 = (&g_17) as ptr ptr c_uchar;
        g_34 = (&g_35) as ptr S2;
        g34p = (&g_34) as ptr ptr S2;
    }
    func_28(func_86(p_72, np), func_86(p_72, g34p));
}
