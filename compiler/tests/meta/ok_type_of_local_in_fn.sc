// mode: run
// exit: 22
// q: Q199
// ISS-669(a): `meta.type_of` on a local of a run-time function body reported
// `E399: 'a' has no type yet`.  A parameter worked and a `comptime fn` body
// local worked (ok_type_of_body_local.sc), but in a run-time body the CT call
// is expanded while the body's HIR is being built, before the typer reaches
// the declaration and records `st->ty` on the binder -- so the annotation was
// not on the local yet.  The HIR builder now records the declared type on
// every binder of an annotated `const`/`var` (src/sema/hir_build_stmt.c),
// exactly where a parameter's is recorded, and `type_of` elaborates it on
// demand.
//
// code(t) classifies the type name `tn(t)` returns: 1 for i32, 2 for i64,
// 4 for u8, 8 otherwise.  main sums code(a) + code(b)*2 + code(u)*4 +
// code(a + 1) = 1 + 4 + 16 + 1 = 22, so every local's declared type reached
// `type_of` (and an operator applied to a local is typed too).
use m = include("../../std/meta.sc");

comptime fn tn(t: expr) -> str(static) { return m.type_name(m.type_of(t)); }

comptime fn code(t: expr) -> token {
    const got: str(static) = tn(t);
    if got == "i32" { return quote { 1 }; }
    if got == "i64" { return quote { 2 }; }
    if got == "u8" { return quote { 4 }; }
    return quote { 8 };
}

fn main() -> i32 {
    const a: i32 = 1;
    var b: i64 = 2;
    const u: u8 = 3;
    const n: i32 = code(a) + code(b) * 2 + code(u) * 4 + code(a + 1);
    return n + (b as i32) - 2;
}
