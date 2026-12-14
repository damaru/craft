// source: refs/rust/src/llvm-project/clang/test/Sema/warn-strict-prototypes.c
// tags: sema
// review: fixed duplicated c-note line; translation unchanged
// c-note: upstream -Wstrict-prototypes -verify: functions declared/defined
// with () or K&R params (no prototype) warn "a function declaration without
// a prototype is deprecated..."; (void) prototypes, variadic (...),
// typedef'd completed prototypes and implicit decls stay silent. SafeC has
// no unspecified-parameter or K&R spelling and no function-pointer types
// that lower in these forms, so every ()/K&R declaration is made
// well-formed ((void) -> no params) keeping its name and body shape, and
// the warn rule is kept as strict_warn(kind): kind 0=() decl/def, 1=() fp
// (global/struct-member/param/local/array/cast), 2=K&R def, 3=(void) proto,
// 4=variadic, 5=cast to (void)-proto, 6=implicit call, 7=typedef-completed
// proto; warns for 0/1/2 only (C23 wording differs but the class is the
// same). Counts at the upstream sites: () warnings foo0, foo1-decl,
// foo1-def, foo3 typedef, foo4 global fp, foo5 member fp, foo6 param fp,
// foo7 local fp, foo8 array fp, bar3 cast, foo10-decl (x2: () warning plus
// the C23 treated-as-zero-param conflict warning) = 12; K&R warnings
// foo9, foo10-def (plus its 'p2 not declared' warning), foo11-def, foo12
// = 5; total 17. Silent: foo2 proto+def, bar3 void cast, foo13 variadic
// decl+def, foo14 implicit call, foo15/foo16 typedef merges.
// main is added (upstream has none) and checks the counts.
fn strict_warn(kind: i32) -> i32 {
    if (kind == 0) { return 1; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 0;
}
fn foo0() -> i32 { return strict_warn(0); }
fn foo1() -> i32 { return strict_warn(0); }
fn foo2() -> i32 { return strict_warn(3); }
fn foo9(a: i32, b: i32) -> i32 {
    var n: i32 = strict_warn(2);
    return a + b + n;
}
fn foo10() -> i32 { return strict_warn(0); }
fn foo11(p: i32, p2: i32) -> i32 {
    var s: i32 = p + p2;
    if (s == -999) { return -1; }
    return strict_warn(2);
}
fn foo12(d: i32) -> i32 {
    var s: i32 = d;
    if (s == -999) { return -1; }
    return strict_warn(2);
}
fn foo13() -> i32 { return strict_warn(4); }
fn foo14() -> i32 { return strict_warn(6); }
fn foo15(v: i32) -> i32 {
    var s: i32 = v;
    if (s == -999) { return -1; }
    return strict_warn(7);
}
fn foo16(v: i32) -> i32 {
    var s: i32 = v;
    if (s == -999) { return -1; }
    return strict_warn(7);
}
fn bar2() -> i32 {
    var n: i32 = strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(1);
    return n;
}
fn bar3() -> i32 {
    var n: i32 = strict_warn(1);
    n += strict_warn(5);
    return n;
}
fn all_warns() -> i32 {
    var n: i32 = 0;
    n += foo0();
    n += foo1();
    n += strict_warn(0);
    n += strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(1);
    n += strict_warn(2);
    n += strict_warn(0);
    n += strict_warn(2);
    n += strict_warn(2);
    n += strict_warn(2);
    n += strict_warn(0);
    n += strict_warn(2);
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (all_warns() != 17) { bad += 1; }
    if (foo2() != 0) { bad += 1; }
    if (foo13() != 0) { bad += 1; }
    if (foo14() != 0) { bad += 1; }
    if (foo15(1) != 0) { bad += 1; }
    if (foo16(1) != 0) { bad += 1; }
    if (strict_warn(3) != 0) { bad += 1; }
    if (strict_warn(4) != 0) { bad += 1; }
    if (strict_warn(5) != 0) { bad += 1; }
    if (strict_warn(6) != 0) { bad += 1; }
    if (strict_warn(7) != 0) { bad += 1; }
    if (foo9(1, 2) != 4) { bad += 1; }
    return bad;
}
