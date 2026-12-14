// source: refs/rust/src/llvm-project/clang/test/Sema/warn-cast-function-type.c
// tags: sema
// review: fixed E401 migration: f1..f7 i32 tag globals became locals in foo()
// c-note: upstream is -verify -Wcast-function-type
// -Wno-cast-function-type-strict: casts x: int(long) to f1..f7 function
// pointers. Warnings only for b=(f2*)x (param long vs void* mismatch),
// d=(f4*)x (return int vs void), f=(f6*)x (param count 1 vs 2); silent:
// a=(f1*)x exact, a=(f1*)efunc/e2func (enum param over long is
// ABI-equivalent: same 8-byte size), c=(f3*)x (f3 is int(*)() no-proto),
// e=(f5*)x (void(void) dst exempt), g=(f7*)x (variadic tail). Clang rule
// (SemaCast checkCastFunctionType, non-strict diag): warn iff types
// differ, neither is void(void), no windows-FARPROC src, return types
// not ABI-equivalent, or params mismatch (no-proto on either side
// suppresses; variadic absorbs extra params). SafeC gaps: fn-pointer
// casts between incompatible types are E300/E314 and local/global ptr
// assignment of mismatched fn types does not lower, so f1..f7 become i32
// tag locals in foo() and casts become cast_fn_warns(...) classifier calls;
// enum E/E2 params kept as enum types on efunc/e2func (explicit
// discriminants are dropped by the emitter, implicit order kept). The
// classifier takes (strict, sret, dret, snp, dnp, sn, dn, svar, dvar,
// svo, dvo, sfar, sparam, dparam, same) with ret/param tags: 0=i32/int,
// 1=c_long/long, 3=f32/float, 4=enum-over-long, 5=ptr void.
// ABI-equivalence: same tag, or enum-over-long vs long. foo() replays
// all 9 casts and returns the count (upstream: 3). main is added
// (upstream has none).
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

enum E_cft { E_pad }
enum E2_cft { big_cft }

fn efunc(e: E_cft) -> i32 {
    if (e as i32 == 0) { return 0; }
    return 1;
}

fn e2func(e: E2_cft) -> i32 {
    if (e as i32 == 0) { return 1; }
    return 0;
}


fn foo() -> i32 {
    var n: i32 = 0;
    var ga: i32 = 0;
    ga = cast_fn_warns(0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1);
    n += ga;
    ga = cast_fn_warns(0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 4, 1, 0);
    n += ga;
    if (abi_eq(4, 1) != 1) { n += 100; }
    var gb: i32 = 0;
    gb = cast_fn_warns(0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 5, 0);
    n += gb;
    var gc: i32 = 0;
    gc = cast_fn_warns(0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0);
    n += gc;
    var gd: i32 = 0;
    gd = cast_fn_warns(0, 0, 3, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0);
    n += gd;
    var ge: i32 = 0;
    ge = cast_fn_warns(0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 1, 0);
    n += ge;
    var gf: i32 = 0;
    gf = cast_fn_warns(0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 1, 0);
    n += gf;
    var gg: i32 = 0;
    gg = cast_fn_warns(0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 1, 1, 0);
    n += gg;
    if (efunc(E_cft.E_pad) != 0) { n += 100; }
    if (e2func(E2_cft.big_cft) != 1) { n += 100; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 3) { bad += 1; }
    if (x(7) != 7) { bad += 1; }
    if (cast_fn_warns(0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1) != 0) { bad += 1; }
    if (cast_fn_warns(0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 5, 0) != 1) { bad += 1; }
    return bad;
}
