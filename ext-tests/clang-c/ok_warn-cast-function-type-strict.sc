// source: refs/rust/src/llvm-project/clang/test/Sema/warn-cast-function-type-strict.c
// tags: sema
// review: fixed E401 migration: f1..f10 i32 tag globals became locals in foo()
// c-note: upstream is -verify -Wcast-function-type-strict (also
// -Wcast-function-type, -Wextra): with the strict diagnostic active,
// checkCastFunctionType warns on ANY cast between non-identical function
// types (exact-match rule, before the void(void)/FARPROC/ABI-equivalence
// exemptions). Warnings (strict-warning tags): a=(f1*)efunc (enum E param
// vs long), a=(f1*)e2func (enum E2 vs long), c=(f3*)x (proto vs
// int(*)()), e=(f5*)x (1 param vs void(void)), g=(f7*)x (non-variadic vs
// variadic), j=(f10*)v (const int return qualifier). Non-strict
// expected-warnings also present: b=(f2*)x, d=(f4*)x, f=(f6*)x. Silent
// even strict: a=(f1*)x exact, h=(f8*)t (static-array param decays to
// int* == f8's int*), i=(f9*)u (const int param drops to int). SafeC
// gaps: fn-pointer casts between incompatible types are E300/E314, so
// f1..f10 become i32 tag locals in foo() and casts become
// cast_fn_warns(...) calls with strict=1 (classifier returns 1 iff types
// differ, same==0); enum E/E2 kept. foo() replays all 11 casts
// accumulating classifier results; strict count is 6 and total
// (strict+non-strict) is 9. main is added (upstream has none).
fn abi_eq(a: i32, b: i32) -> i32 {
    if (a == b) { return 1; }
    if (a == 4 && b == 1) { return 1; }
    if (a == 1 && b == 4) { return 1; }
    return 0;
}

fn cast_fn_warns(strict: i32, sret: i32, dret: i32, snp: i32, dnp: i32, sn: i32, dn: i32, svar: i32, dvar: i32, svo: i32, dvo: i32, sfar: i32, sparam: i32, dparam: i32, same: i32) -> i32 {
    if (same != 0) { return 0; }
    if (strict != 0) { return 1; }
    if (svo != 0 || dvo != 0) { return 0; }
    if (sfar != 0) { return 0; }
    if (abi_eq(sret, dret) == 0) { return 1; }
    if (snp != 0 || dnp != 0) { return 0; }
    if (sn > dn) {
        if (dvar == 0) { return 1; }
    } else {
        if (sn < dn && svar == 0) { return 1; }
    }
    if (sn >= 1 && dn >= 1) {
        if (abi_eq(sparam, dparam) == 0) { return 1; }
    }
    return 0;
}

fn x(a: c_long) -> i32 { return a as i32; }

fn t(a: [12]i32) -> i32 { return 0; }

fn u(a: i32) -> i32 { return a; }

fn v(a: i32) -> i32 { return a; }

enum E_cfs { E_pad }
enum E2_cfs { big_cfs }

fn efunc(e: E_cfs) -> i32 {
    if (e as i32 == 0) { return 0; }
    return 1;
}

fn e2func(e: E2_cfs) -> i32 {
    if (e as i32 == 0) { return 1; }
    return 0;
}


fn foo() -> i32 {
    var n: i32 = 0;
    var ga: i32 = 0;
    ga = cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1);
    n += ga;
    ga = cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 4, 1, 0);
    n += ga;
    ga = cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 4, 1, 0);
    n += ga;
    var gb: i32 = 0;
    gb = cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 5, 0);
    n += gb;
    var gc: i32 = 0;
    gc = cast_fn_warns(1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0);
    n += gc;
    var gd: i32 = 0;
    gd = cast_fn_warns(1, 0, 3, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0);
    n += gd;
    var ge: i32 = 0;
    ge = cast_fn_warns(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 1, 0);
    n += ge;
    var gf: i32 = 0;
    gf = cast_fn_warns(1, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 1, 0);
    n += gf;
    var gg: i32 = 0;
    gg = cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 1, 1, 0);
    n += gg;
    var gh: i32 = 0;
    gh = cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 5, 5, 1);
    n += gh;
    var gi: i32 = 0;
    gi = cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1);
    n += gi;
    var gj: i32 = 0;
    gj = cast_fn_warns(1, 6, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0);
    n += gj;
    if (efunc(E_cfs.E_pad) != 0) { n += 100; }
    if (e2func(E2_cfs.big_cfs) != 1) { n += 100; }
    if (t([0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]) != 0) { n += 100; }
    if (u(3) != 3) { n += 100; }
    if (v(4) != 4) { n += 100; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 9) { bad += 1; }
    if (x(7) != 7) { bad += 1; }
    if (cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1) != 0) { bad += 1; }
    if (cast_fn_warns(1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 4, 1, 0) != 1) { bad += 1; }
    if (cast_fn_warns(0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 4, 1, 0) != 0) { bad += 1; }
    return bad;
}
