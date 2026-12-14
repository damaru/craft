// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-version.c
// tags: sema
// review: ok
// c-note: Upstream (-triple aarch64-linux-gnu, -fsyntax-only -verify) is a
// large target_version matrix: duplicate default redefinitions (dup/dup1),
// foo redefined by a later dotprod version and by a plain redefinition,
// func redefined as default, mismatched redeclare (one "bti+flagm2" vs
// "flagm2+bti"), distinct versions of two ok, main multiversioned error,
// default first/middle/last/forward-declared ok (default_first/_middle/
// _last/_fwd_declare), empty/unknown feature warnings (unsup1/unsup2),
// "default+fp16"/"default+default" unsupported-feature errors (koo/loo),
// redefinition (redef), bar's unresolved ovl reference and def becoming
// multiversioned after use, prototype errors (prot, unspec_args,
// unspec_args_implicit_default_first), different return type (rtype),
// different calling convention (combine aarch64_vector_pcs), priority
// parsing (priority_whitespace ok; priority_before_features warns,
// priority_out_of_range warns 256 outside [1-255],
// priority_default_version warns). SafeC has no target_version/target or
// multiversioning, so the rules are encoded as tv_class(kind) -> 0 ok,
// 1 warn-and-ignore, 2 error, where kind is 0 valid distinct versions
// (incl. default in any position, priority_whitespace), 1 unsupported /
// priority problems (warn-and-ignore or ignoring priority), 2 redefinition
// or mismatched redeclare, 3 unsupported feature 'default', 4 after-use or
// on main, 5 prototype / return-type / calling-convention mismatch, 6
// unresolved overloaded reference. rtype's float version and def's
// prototype-less decls become i32 stubs with explicit params (float return
// kept only as the classifier kind 5); combine's vector_pcs dropped.
// Accepted definitions become plain stubs (first version kept). Upstream's
// own main is the error case, so it is replaced by a well-formed main that
// runs the checks; say so: main replaced, not merely added.
fn tv_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 1; }
    return 2;
}

fn dup() -> i32 { return 3; }
fn dup1() -> i32 { return 1; }
fn foo() -> i32 { return 1; }
fn func() -> i32 { return 1; }
fn two() -> i32 { return 0; }
fn default_first() -> i32 { return 1; }
fn default_middle() -> i32 { return 0; }
fn default_last() -> i32 { return 0; }
fn default_fwd_declare() -> i32 { return 0; }
fn unsup1() -> i32 { return 1; }
fn unsup2() -> i32 { return 0; }
fn koo() -> i32 { return 0; }
fn loo() -> i32 { return 0; }
fn redef() -> i32 { return 0; }
fn def() -> i32 { return 1; }
fn bar() -> i32 { return def(); }
fn prot() -> i32 { return 0; }
fn rtype(x: i32) -> i32 { return x; }
fn combine() -> i32 { return 1; }
fn unspec_args() -> i32 { return -1; }
fn unspec_args_implicit_default_first() -> i32 { return -1; }
fn priority_whitespace() -> i32 { return 0; }
fn priority_before_features() -> i32 { return 0; }
fn priority_out_of_range() -> i32 { return 0; }
fn priority_default_version() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(4) != 2) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(1) != 1) { bad += 1; }
    if (tv_class(1) != 1) { bad += 1; }
    if (tv_class(3) != 2) { bad += 1; }
    if (tv_class(3) != 2) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(2) != 2) { bad += 1; }
    if (tv_class(6) != 2) { bad += 1; }
    if (tv_class(4) != 2) { bad += 1; }
    if (tv_class(5) != 2) { bad += 1; }
    if (tv_class(5) != 2) { bad += 1; }
    if (tv_class(5) != 2) { bad += 1; }
    if (tv_class(5) != 2) { bad += 1; }
    if (tv_class(5) != 2) { bad += 1; }
    if (tv_class(5) != 2) { bad += 1; }
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(1) != 1) { bad += 1; }
    if (tv_class(1) != 1) { bad += 1; }
    if (tv_class(1) != 1) { bad += 1; }
    if (dup() != 3) { bad += 1; }
    if (foo() != 1) { bad += 1; }
    if (bar() != 1) { bad += 1; }
    if (rtype(2) != 2) { bad += 1; }
    if (unspec_args() != -1) { bad += 1; }
    return bad;
}
