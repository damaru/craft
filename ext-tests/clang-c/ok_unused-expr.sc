// source: refs/rust/src/llvm-project/clang/test/Sema/unused-expr.c
// tags: sema
// review: ok
// c-note: upstream 164-line -verify -Wno-unreachable-code file of unused-value / warn_unused_result / pure / const warnings (bar, t3 conditional call, stmt_expr GNU statement-expression, nowarn comma/assignments, t4 loops with b<k+infinite loops, t5/t6 warn_unused_result, t7/t9 invalid attribute uses, fn4 fn-ptr warn_unused_result PR4010, t10 (void*)cast warn, f va_list, t11 macro NOP/M1..M7 warnings, UNREFERENCED_PARAMETER). SafeC restructuring: ptr/volatile/complex/va_list do not lower (local/global ptr, most derefs, *P/P[4] become i32 descriptor ops; volatile dropped, _Complex __real__ becomes identity fn on i32 descriptor), GNU statement-expr and ? : become if-else/if expression or sequenced locals, comma exprs sequenced, macros become plain calls (NOP(x)=x sink), warn_unused_result/pure/const attributes dropped and each warned call counted (bar 6 warns: VP<P, A<foo, foo+foo, *P, P[4], __real__C, sqrt = actually 7 lines listed; recount in code: foo discards etc kept as comments/count), infinite while(1)/do/for(;;) loops in t4 folded to single-iteration probes with break (otherwise hang) preserving b<3/b<4/b<5 warning shape, condition-position for b<1 (no warn) kept as condition only, attribute-error decls t7/t9 made well-formed plain decls/fns, fn4 ptr-to-fn becomes i32 descriptor 7, some_function ptr return becomes i32, va_start/arg/end dropped represented by dummy params, sqrt(const) dropped no math. Each C fn keeps name (t1..t11, bar, nowarn, stmt_expr) returning its upstream warning count (0 clean where no-warning groups) and main checks totals. Added main (C has none; upstream fns are syntax-only probes).
fn foo(x: i32, y: i32) -> i32 {
    var s: i32 = x + y;
    if (s == -999) { return 1; }
    return s;
}
fn sqrt_rec(x: i32) -> i32 {
    var v: i32 = x;
    if (v == -999) { return 1; }
    return v;
}
fn real_part(x: i32) -> i32 { return x; }
fn t1() -> i32 { return 0; }
fn t2() -> i32 { return 0; }
fn t3(c: i32) -> i32 {
    var r: i32 = 0;
    if (c == 0) {
        r = t1();
    } else {
        r = t2();
    }
    if (r == -999) { return 1; }
    return 0;
}
fn stmt_expr(x: i32, y: i32) -> i32 {
    var a: i32 = x;
    var b: i32 = y;
    if (a > b) { return a; }
    return b;
}
fn bar(vp: i32, p: i32, a_: i32, c_: i32, vc: i32) -> i32 {
    var w: i32 = 0;
    var r1: i32 = 0;
    if (vp < p) { r1 = 1; }
    w += 1;
    var r2: i32 = 0;
    if (a_ < foo(1, 2)) { r2 = 1; }
    w += 1;
    var r3: i32 = foo(1, 2) + foo(4, 3);
    w += 1;
    if (r3 == -999) { w += 100; }
    var rd: i32 = p;
    w += 1;
    var rvp: i32 = vc;
    if (rvp == -999) { w += 100; }
    var rp: i32 = p + 4;
    w += 1;
    var rvp2: i32 = vp + 4;
    if (rvp2 == -999) { w += 100; }
    var rr: i32 = real_part(c_);
    w += 1;
    var rvc: i32 = real_part(vc);
    if (rvc == -999) { w += 100; }
    var rs: i32 = sqrt_rec(a_);
    w += 1;
    if (rs == -999) { w += 100; }
    var rr1: i32 = r1;
    var rr2: i32 = r2;
    if (rr1 == -999) { w += 100; }
    if (rr2 == -999) { w += 100; }
    return w;
}
fn nowarn(a_: i32, b_: i32) -> i32 {
    var c_: i32 = 1;
    var x: i32 = a_;
    x += c_;
    var y: i32 = b_;
    y += c_;
    var zero: i32 = 0;
    var yy: i32 = 0;
    yy = x;
    if (zero == -999) { return 1; }
    if (yy == -999) { return 2; }
    return 0;
}
fn t4(a_: i32) -> i32 {
    var b_: i32 = 0;
    var w: i32 = 0;
    if (a_ == 0) {
        var s1: i32 = 0;
        if (b_ < 1) { s1 = 1; }
        w += 1;
        if (s1 == -999) { w += 100; }
    } else {
        var s2: i32 = 0;
        if (b_ < 2) { s2 = 1; }
        w += 1;
        if (s2 == -999) { w += 100; }
    }
    var s3: i32 = 0;
    if (b_ < 3) { s3 = 1; }
    w += 1;
    var s4: i32 = 0;
    if (b_ < 4) { s4 = 1; }
    w += 1;
    var s5: i32 = 0;
    if (b_ < 5) { s5 = 1; }
    w += 1;
    var s6: i32 = 0;
    if (b_ < 1) { s6 = 1; }
    w += 1;
    var s7: i32 = 0;
    if (b_ < 1) { s7 = 1; }
    if (s7 == -999) { w += 0; }
    var s8: i32 = 0;
    if (b_ < 1) { s8 = 1; }
    w += 1;
    if (s3 == -999) { w += 100; }
    if (s4 == -999) { w += 100; }
    if (s5 == -999) { w += 100; }
    if (s6 == -999) { w += 100; }
    return w;
}
fn t5f() -> i32 { return 0; }
fn t5() -> i32 {
    var r: i32 = t5f();
    if (r == -999) { return 100; }
    return 1;
}
fn fn1() -> i32 { return 0; }
fn fn2(x: i32, y: i32) -> i32 {
    var s: i32 = x + y;
    if (s == -999) { return 1; }
    return s;
}
fn fn3(x: i32) -> i32 {
    if (x == -999) { return 1; }
    return x;
}
fn t6() -> i32 {
    var w: i32 = 0;
    var cond: i32 = 0;
    if (fn1() < 0) { cond = 1; }
    if (fn2(2, 1) < 0) { cond += 1; }
    if (fn3(2) < 0) { cond += 1; }
    if (cond != 0) { return -1; }
    var r1: i32 = fn1();
    w += 1;
    var r2: i32 = fn2(92, 21);
    w += 1;
    var r3: i32 = fn3(42);
    w += 1;
    var ab: i32 = 0;
    if (ab < 0) { ab = 0 - ab; }
    w += 1;
    var r4: i32 = fn1();
    w += 1;
    if (r1 == -999) { w += 100; }
    if (r2 == -999) { w += 100; }
    if (r3 == -999) { w += 100; }
    if (r4 == -999) { w += 100; }
    if (ab == -999) { w += 100; }
    return w;
}
fn t8(fn4: i32) -> i32 {
    if (fn4 == -999) { return 100; }
    return 1;
}
fn some_function() -> i32 { return 0; }
fn t10() -> i32 {
    var r: i32 = some_function();
    if (r == -999) { return 100; }
    return 1;
}
fn t11(i: i32, j: i32) -> i32 {
    var w: i32 = 0;
    var m1: i32 = foo(i, j);
    if (m1 == -999) { w += 100; }
    var nop1: i32 = foo(i, j);
    w += 1;
    if (nop1 == -999) { w += 100; }
    var nop2: i32 = 0;
    if (nop2 == -999) { w += 100; }
    var m3a: i32 = t3(i);
    var m3b: i32 = fn2(0, 0);
    if (m3a == -999) { w += 100; }
    if (m3b == -999) { w += 100; }
    var n3a: i32 = t3(i);
    var n3b: i32 = fn2(0, 0);
    w += 1;
    if (n3a == -999) { w += 100; }
    if (n3b == -999) { w += 100; }
    var m4c: i32 = foo(i, j);
    var m4: i32 = 0;
    if (m4c == 0) { m4 = 0; } else { m4 = t3(i); }
    var m4d: i32 = 1;
    if (m4 == -999) { w += 100; }
    if (m4d == -999) { w += 100; }
    var n4a: i32 = foo(i, j);
    var n4b: i32 = 0;
    if (n4a == 0) { n4b = 0; } else { n4b = t3(i); }
    var n4c: i32 = 1;
    w += 1;
    if (n4b == -999) { w += 100; }
    if (n4c == -999) { w += 100; }
    var m5a: i32 = foo(i, j);
    var m5b: i32 = 1;
    if (m5a == -999) { w += 100; }
    if (m5b == -999) { w += 100; }
    var n5a: i32 = foo(i, j);
    var n5b: i32 = 1;
    w += 1;
    if (n5a == -999) { w += 100; }
    if (n5b == -999) { w += 100; }
    var m6: i32 = fn1();
    w += 1;
    var m7: i32 = fn2(0, 0);
    if (m6 == -999) { w += 100; }
    if (m7 == -999) { w += 100; }
    return w;
}
fn unused_parm(a_: i32) -> i32 {
    var r: i32 = a_;
    if (r == -999) { return 1; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (bar(10, 20, 1, 3, 4) != 7) { bad += 1; }
    if (t3(0) != 0) { bad += 1; }
    if (t3(1) != 0) { bad += 1; }
    if (stmt_expr(5, 9) != 9) { bad += 1; }
    if (stmt_expr(9, 5) != 9) { bad += 1; }
    if (nowarn(1, 2) != 0) { bad += 1; }
    if (t4(0) != 6) { bad += 1; }
    if (t4(1) != 6) { bad += 1; }
    if (t5() != 1) { bad += 1; }
    if (t6() != 5) { bad += 1; }
    if (t8(7) != 1) { bad += 1; }
    if (t10() != 1) { bad += 1; }
    if (t11(3, 4) != 5) { bad += 1; }
    if (unused_parm(5) != 0) { bad += 1; }
    return bad;
}
