// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42716.c
// tags: portable c89 gcc-ext
// c-note: the GNU omitted-middle ?: in foo becomes an if: the
// c-note: condition is computed in i32/c_longlong and its 0/1 value
// c-note: is returned when true (the middle operand is the condition
// c-note: expression itself). safe is declaration-only extern "C".
// c-note: Dereferences of p_52/l_55 and reads of g_13/g_17 are
// c-note: sequenced into temps inside unsafe; the bool subexpression
// c-note: becomes 0/1 explicitly for the c_longlong parameter.
var g_13: i32 = 0;
var g_17: c_uint = 0;
extern "C" {
    fn safe(a: i32, b: i32) -> i32;
}
fn foo(si1: c_longlong, si2: c_short) -> c_short {
    var cond: bool = (((si1 > (0 as c_longlong)) && ((si2 as c_longlong) > (0 as c_longlong))) || (((si1 < (0 as c_longlong)) && ((si2 as c_longlong) < (0 as c_longlong))) && (si1 < ((1 as c_longlong) - (si2 as c_longlong)))));
    if (cond) {
        return 1 as c_short;
    }
    var sum: c_longlong = si1 + (si2 as c_longlong);
    return sum as c_short;
}
fn bar(p_51: c_short, p_52: ptr c_short) -> void {
    var l_55: ptr i32 = null;
    var p52v: i32 = 0;
    var l55v: i32 = 0;
    var g13v: i32 = 0;
    var g17v: c_uint = 0;
    unsafe {
        l_55 = (&g_13) as ptr i32;
        p52v = (*p_52) as i32;
        l55v = (*l_55);
        g13v = g_13;
        g17v = g_17;
    }
    var inner: bool = (((p52v & l55v) == g13v) && ((g17v as i32) >= 1));
    var iv: c_longlong = 0;
    if (inner) {
        iv = 1 as c_longlong;
    }
    var fr: c_short = foo(iv, 0 as c_short);
    var cond2: bool = g13v != (fr as i32);
    var cv: i32 = 0;
    if (cond2) {
        cv = 1;
    }
    var rv: i32 = safe(p52v, cv);
    if (rv != 0) {
    }
}
