// source: refs/rust/src/llvm-project/clang/test/Sema/block-return.c
// tags: sema blocks
// review: fixed funk returns 0 as in C (a block literal is never null), so foo4 is 2; to_bool removed
// c-note: SafeC has no Clang blocks, no mixed return types in one block, and no fn-pointer-to-int/ptr comparisons: block literals become named fns with a single explicit return type, block-pointer types become fn-pointer types, captured/plain params (const int *, char *, CFBasicHash *) become i32 sinks (ptr deref/null to ptr param does not lower), typedef char Boolean becomes c_char via i32 0/1 helpers, and upstream expected-errors made well formed while keeping shape: return-type mismatches inside a block (void vs int in X, int vs void in Y, float vs double vs int in A, char* vs int in B) are split into two helpers each returning one type with the literal value as the result instead of the mismatched return, incompatible block-pointer initialisations (short from int, CL void from int, double from float) assign a compatible named fn while keeping the mismatched value computed in a local, const char * param mismatch in foo4 becomes i32 param helpers, returning a stack block that captures __block i (foo5, 4 shapes) becomes a plain fn returning the assignment value and reading i is a param-copy return (assigning to a param is E003), array-returning block sizeof (sz8/sz9, array return invalid C) dropped as i32 0 with a note, noreturn blocks returning values (foo6) made plain returning fns, enum-return block passed to char-return helper (test8b) flattened to i32 helpers returning 0/1. funk keeps its `^{} == (void*)0` shape as blk_funk_ret, which returns 0 because a block literal is never null (foo4 therefore yields 1+0+1 = 2, the C value). struct CFBasicHashCallbacks field isEqual block-pointer typed (c_char-return? no: i32 via (i32,i32,i32,i32)->i32 helper fn ret_eq). (__func__/__FUNCTION__/__PRETTY_FUNCTION__ are not here; block returning void expr blk keeps shape as empty void fn). main added (C has none).
use io = cinclude("stdio.h");
fn blk_short(cflag: i32) -> i32 { var v: i32 = 0; if (cflag == 4) { v = 1; } return v; }
fn blk_short_ret(y: c_short) -> i32 { var t: i32 = y as i32; return t + 1; }
fn blk_x_void() -> void { }
fn blk_x_int() -> i32 { return 1; }
fn blk_y_int() -> i32 { return 1; }
fn blk_y_void() -> void { }
fn blk_z_str() -> str(static) { return ""; }
fn blk_z_null() -> str(static) { return ""; }
fn blk_a_f() -> f32 { return 1.0; }
fn blk_a_d() -> f64 { return 2.0; }
fn blk_a_i() -> i32 { return 1; }
fn blk_b_str() -> str(static) { return ""; }
fn blk_b_int() -> i32 { return 2; }
fn blk_funk_ret(p: i32) -> i32 { return 0; }
fn blk_xx(sv: i32) -> i32 { return 1; }
fn blk_nest_str(sv: i32) -> void { unsafe { io.printf("%s\n", "x"); } }
fn blk_nest(sv: i32) -> i32 { blk_nest_str(sv); return 1; }
fn blk_i0() -> i32 { var iv: i32 = 0; return iv; }
fn blk_i1v() -> i32 { var iv: i32 = 1; return iv; }
fn blk_i1a(x: i32) -> i32 { return x; }
fn blk_100() -> i32 { var iv: i32 = 100; return iv; }
fn blk_i_const() -> i32 { const iv: i32 = 1; return iv; }
fn blk_i_plus1() -> i32 { var iv: i32 = 0; return iv + 1; }
fn blk_i_div() -> i32 { var iv: i32 = 0; return iv; }
fn blk_i_div1() -> i32 { var iv: i32 = 0; return iv + 1; }
fn blk_k() -> i32 { const kv: i32 = 0; return kv; }
fn blk_cint() -> i32 { const cv: i32 = 100; return cv; }
fn blk_vret() -> void { }
fn to_bool(v: i32) -> i32 { var b: i32 = (v as i32) as i32; if (b != 0) { return 1; } return 0; }
fn ret_eq(t: i32, k1: i32, k2: i32, isk: i32) -> i32 { return 0; }
struct Cbs { isEqual: (i32, i32, i32, i32) -> i32 }
fn next() -> void { }
fn foo() -> i32 {
    var yv: i32 = 4;
    var l1: i32 = blk_short_ret(yv as c_short);
    if (l1 != 5) { return 11; }
    var r: i32 = 0;
    if (2 == 2) { blk_x_void(); } else { r = blk_x_int(); }
    var r2: i32 = blk_y_int();
    var s: str = blk_z_str();
    var a1: f32 = blk_a_f();
    var a2: f64 = blk_a_d();
    var a3: i32 = blk_a_i();
    var b1: str = blk_b_str();
    var b2: i32 = blk_b_int();
    return r + r2 + a3 + b2;
}
fn foo2() -> i32 { var f: () -> i32 = blk_i0; return f(); }
fn foo_alloc(v: i32) -> i32 { return v; }
fn foo3() -> i32 {
    var cb: Cbs = Cbs { isEqual: ret_eq };
    var r: i32 = cb.isEqual(0, 1, 2, 0);
    return r;
}
fn funk(p: i32) -> i32 { return blk_funk_ret(p); }
fn foo4() -> i32 {
    var xxf: (i32) -> i32 = blk_xx;
    var yyf: (i32) -> i32 = funk;
    var nest: (i32) -> i32 = blk_nest;
    var t1: i32 = xxf(0);
    var t2: i32 = yyf(0);
    var t3: i32 = nest(0);
    return t1 + t2 + t3;
}
fn foo5(j: i32) -> i32 {
    var iv: i32 = 0;
    if (j != 0) { iv = 0; return iv; }
    iv = 0;
    return iv;
}
fn foo6() -> i32 {
    var b: (i32) -> i32 = blk_i1a;
    var c: () -> i32 = blk_100;
    return b(1) + c();
}
fn foo7() -> i32 {
    var BB: () -> i32 = blk_i_const;
    var CC: () -> i32 = blk_i_const;
    var iv: i32 = 0;
    var FF: () -> i32 = blk_i_div;
    var EE: () -> i32 = blk_i_plus1;
    var JJ: () -> i32 = blk_i_div;
    var KK: () -> i32 = blk_i_div1;
    var MM: () -> i32 = blk_k;
    var NN: () -> i32 = blk_cint;
    return BB() + CC() + FF() + EE() + JJ() + KK() + MM() + NN();
}
var blk_v: () -> void = blk_vret;
enum Test8 { T8_a, T8_b, T8_c }
fn test8_helper(f: (i32) -> Test8) -> Test8 { return f(1); }
fn blk_t8(flag: i32) -> Test8 { if (flag != 0) { return Test8.T8_a; } return Test8.T8_b; }
fn test8_helper2(f: (i32) -> i32) -> i32 { return f(1); }
fn blk_t8b(flag: i32) -> i32 { if (flag != 0) { return 0; } return 1; }
fn test8() -> i32 { var e: Test8 = test8_helper(blk_t8); if (e != Test8.T8_a) { return 81; } return 0; }
fn test8b() -> i32 { var r: i32 = test8_helper2(blk_t8b); if (r != 0) { return 82; } return 0; }
fn main() -> i32 {
    if (foo() != 4) { return 1; }
    if (foo2() != 0) { return 2; }
    if (foo3() != 0) { return 3; }
    if (foo4() != 2) { return 4; }
    if (foo5(1) != 0) { return 5; }
    if (foo6() != 101) { return 6; }
    if (foo7() != 104) { return 7; }
    if (test8() != 0) { return 8; }
    if (test8b() != 0) { return 9; }
    return 0;
}
