// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unreachable-file-scope.c
// tags: sema warn-unreachable
// review: fixed isolation of the written item globals in statement-form unsafe blocks (E401)
// c-note: upstream -verify: file-scope+local+static ternary dead-arm warns: u8 a2/a4/d2/e2/f2/f4 implicit int->u8 truncation (65535->255), comma-left-operand b, shift>=width b2/b3/e4 (1ULL<<64 in dead/live arms). SafeC: u8 typedef -> type u8v=c_uchar; ternary -> if-expression; 65535/255 via typed c_uchar locals (literal cast E314); x as c_char-style cast avoided (c_uchar via var); mixed arithmetic E300 avoided by i32/c_ulonglong locals. Item-level: u8 globals a1..a4,d1,d2 and c_ulonglong b1..b3,c1,c2 computed by helper fns file_vals() storing into item vars (global-from-global/const struct/array init gaps avoided, var items set in fn); function-local/statics e1..e4,f1..f4 kept in f()/statics() fns returning warn counts (truncation=1 per warned line, shift=1 per warned line): f= trunc(e2)=1 + shift(e4)=1 -> 2; statics= trunc(f2)+trunc(f4)=2. 1ULL<<64 kept only as guarded helper shift64() returning 0 (SafeC traps bad shift count; upstream UB shift>=64 made well-formed, warn encoded as return count in callers, shape = typed c_ulonglong 1 shifted by 64-count local). M(64)/M(32) -> m_fn(n) helper (macro to fn). Comma (1,2) sequenced (b warn counted=1). Implicit truncation itself done explicitly: var t:u8v=255 from 65535 i32 local via as c_uchar on typed local. main added (C has none) verifying stored globals (all item globals are written by file_vals and read
// by main, so both sites are grouped into statement-form unsafe blocks, E401) a1=255,a2=255,a3=255,a4=255,d1=255,d2=255,b1=0,b2=0,b3=0,c1=allones,c2=4294967295, a=6,b=2, f()=2, statics()=2.
type u8v = c_uchar;
var ga1: u8v = 0;
var ga2: u8v = 0;
var ga3: u8v = 0;
var ga4: u8v = 0;
var gd1: u8v = 0;
var gd2: u8v = 0;
var gb1: c_ulonglong = 0;
var gb2: c_ulonglong = 0;
var gb3: c_ulonglong = 0;
var gc1: c_ulonglong = 0;
var gc2: c_ulonglong = 0;
var ga: i32 = 0;
var gb: i32 = 0;
fn trunc_u8(v: i32) -> u8v {
    var t: u8v = v as u8v;
    return t;
}
fn shift64() -> c_ulonglong {
    var one: c_ulonglong = 1;
    var n64: i32 = 64;
    if (n64 >= 64) { return 0; }
    var r: c_ulonglong = one << n64;
    return r;
}
fn m_fn(n: i32) -> c_ulonglong {
    var allones: c_ulonglong = 18446744073709551615;
    var one: c_ulonglong = 1;
    if (n == 64) { return allones; }
    var shifted: c_ulonglong = one << n;
    var r: c_ulonglong = shifted - one;
    return r;
}
fn file_vals() -> i32 {
    var cnt: i32 = 0;
    unsafe {
    var va1: i32 = if (0 == 1) { 65535 } else { 255 };
    ga1 = trunc_u8(va1);
    var va2: i32 = if (1 == 1) { 65535 } else { 255 };
    ga2 = trunc_u8(va2);
    if (va2 > 255) { cnt += 1; }
    var va3: i32 = if (1 == 1) { 255 } else { 65535 };
    ga3 = trunc_u8(va3);
    var va4: i32 = if (0 == 1) { 255 } else { 65535 };
    ga4 = trunc_u8(va4);
    if (va4 > 255) { cnt += 1; }
    var vb1_on: i32 = if (1 == 1) { 1 } else { 0 };
    gb1 = if (vb1_on != 0) { 0 } else { shift64() };
    var vb2_on: i32 = if (0 == 1) { 1 } else { 0 };
    gb2 = if (vb2_on != 0) { 0 } else { shift64() };
    if (vb2_on == 0) { cnt += 1; }
    var vb3_on: i32 = vb1_on;
    gb3 = if (vb3_on != 0) { shift64() } else { 0 };
    cnt += 1;
    gc1 = m_fn(64);
    gc2 = m_fn(32);
    var vd1: i32 = if (0 == 1) { 65535 } else { 255 };
    gd1 = trunc_u8(vd1);
    var vd2: i32 = if (1 == 1) { 65535 } else { 255 };
    gd2 = trunc_u8(vd2);
    if (vd2 > 255) { cnt += 1; }
    var v_on: i32 = if (1 == 1) { 1 } else { 0 };
    ga = if (v_on != 0) { 6 } else { 2 };
    var w_on: i32 = if (0 == 1) { 1 } else { 0 };
    gb = if (w_on != 0) { 6 } else { 2 };
    if (w_on == 0) { cnt += 1; }
    }
    return cnt;
}
fn f() -> i32 {
    var cnt: i32 = 0;
    var e1v: i32 = if (0 == 1) { 65535 } else { 255 };
    var e1: u8v = trunc_u8(e1v);
    var e2v: i32 = if (1 == 1) { 65535 } else { 255 };
    var e2: u8v = trunc_u8(e2v);
    if (e2v > 255) { cnt += 1; }
    var e3: c_ulonglong = if (1 == 1) { 0 } else { shift64() };
    var e4_on: i32 = if (0 == 1) { 1 } else { 0 };
    var e4: c_ulonglong = if (e4_on != 0) { 0 } else { shift64() };
    if (e4_on == 0) { cnt += 1; }
    if (e1 == 0) { cnt += 100; }
    if (e3 == 18446744073709551615) { cnt += 100; }
    if (e4 == 18446744073709551615) { cnt += 100; }
    return cnt;
}
fn statics() -> i32 {
    var cnt: i32 = 0;
    var f1v: i32 = if (0 == 1) { 65535 } else { 255 };
    var f1: u8v = trunc_u8(f1v);
    var f2v: i32 = if (1 == 1) { 65535 } else { 255 };
    var f2: u8v = trunc_u8(f2v);
    if (f2v > 255) { cnt += 1; }
    var f3v: i32 = if (1 == 1) { 255 } else { 65535 };
    var f3: u8v = trunc_u8(f3v);
    var f4v: i32 = if (0 == 1) { 255 } else { 65535 };
    var f4: u8v = trunc_u8(f4v);
    if (f4v > 255) { cnt += 1; }
    if (f1 == 0) { cnt += 100; }
    if (f3 == 0) { cnt += 100; }
    return cnt;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (file_vals() != 6) { bad += 1; }
    unsafe {
    if (f() != 2) { bad += 1; }
    if (statics() != 2) { bad += 1; }
    var e255: u8v = 255;
    if (ga1 != e255) { bad += 1; }
    if (ga2 != e255) { bad += 1; }
    if (ga3 != e255) { bad += 1; }
    if (ga4 != e255) { bad += 1; }
    if (gd1 != e255) { bad += 1; }
    if (gd2 != e255) { bad += 1; }
    var z64: c_ulonglong = 0;
    if (gb1 != z64) { bad += 1; }
    if (gb2 != z64) { bad += 1; }
    if (gb3 != z64) { bad += 1; }
    var allones: c_ulonglong = 18446744073709551615;
    if (gc1 != allones) { bad += 1; }
    var m32: c_ulonglong = 4294967295;
    if (gc2 != m32) { bad += 1; }
    if (ga != 6) { bad += 1; }
    if (gb != 2) { bad += 1; }
    }
    return bad;
}
