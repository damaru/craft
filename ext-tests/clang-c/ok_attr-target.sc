// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target.c
// tags: sema c2x
// review: fixed restored the dropped x86-only stubs no_apx_supported, ndd/ccmp/nf/cf/zu/push2pop2/ppx/jmpabs_enabled and baseline/v2
// c-note: Upstream has five RUN triples (x86_64/aarch64/arm/powerpc/
// ppc64le, -std=c2x -verify) sharing one shape per target branch: a valid
// target string (foo), target() with no argument error (bar), tune=
// supported on x86/aarch64/PPC but unsupported elsewhere, fpmath= warn-
// and-ignore (walrus), unknown CPU hiss (meow), unknown feature woof
// (x86/PPC warn; aarch64 not yet diagnosed), empty arch= ok (turtle),
// unknown+duplicate arch=/cpu=/tune= combinations (pine_tree/oak_tree/
// apple/pear/cherry_tree: unknown CPU, duplicate 'arch='/'cpu='/'tune='),
// branch-protection unsupported on x86 but ok on aarch64 (birch_tree),
// x86-64 / x86-64-v2 baseline warnings, and the x86-only single-function
// (non-multiversioned) features sha/apxf/no-apxf/egpr/ndd/ccmp/nf/cf/zu/
// push2pop2/ppx/jmpabs/multiple_enabled with no diagnostics. SafeC has no
// target attribute, so the rules are encoded as tg_class(kind) -> 0 ok,
// 1 warn-and-ignore, 2 error, where kind is 0 valid string (incl. tune
// on supported target, empty arch=, branch-protection on aarch64, APX
// sub-features), 1 unsupported feature/fpmath=/baseline (warn), 2 unknown
// CPU/tune or duplicate arch=/cpu=/tune= (warn), 3 target() takes-one-
// argument error. The x86_64 branch is the one kept in the stubs (foo/
// baz/turtle/one-off APX fns become plain stubs with their C return
// values); the aarch64/PPC-only spellings are folded into kinds 0-2.
// main added (upstream is -fsyntax-only, no main).
fn tg_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 3) { return 2; }
    return 1;
}

fn foo() -> i32 { return 4; }
fn baz() -> i32 { return 4; }
fn walrus() -> i32 { return 4; }
fn meow() -> i32 { return 4; }
fn bark() -> i32 { return 4; }
fn turtle() -> i32 { return 4; }
fn pine_tree() -> i32 { return 4; }
fn oak_tree() -> i32 { return 4; }
fn birch_tree() -> i32 { return 5; }
fn apple_tree() -> i32 { return 4; }
fn good_target_but_not_for_fmv() -> i32 { return 5; }
fn apx_supported() -> i32 { return 6; }
fn egpr_enabled() -> i32 { return 8; }
fn multiple_enabled() -> i32 { return 17; }
fn no_apx_supported() -> i32 { return 7; }
fn ndd_enabled() -> i32 { return 9; }
fn ccmp_enabled() -> i32 { return 10; }
fn nf_enabled() -> i32 { return 11; }
fn cf_enabled() -> i32 { return 12; }
fn zu_enabled() -> i32 { return 13; }
fn push2pop2_enabled() -> i32 { return 14; }
fn ppx_enabled() -> i32 { return 15; }
fn jmpabs_enabled() -> i32 { return 16; }
fn baseline() -> void {}
fn v2() -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    if (tg_class(0) != 0) { bad += 1; }
    if (tg_class(3) != 2) { bad += 1; }
    if (tg_class(0) != 0) { bad += 1; }
    if (tg_class(1) != 1) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(1) != 1) { bad += 1; }
    if (tg_class(0) != 0) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(1) != 1) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(1) != 1) { bad += 1; }
    if (tg_class(1) != 1) { bad += 1; }
    if (tg_class(0) != 0) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(0) != 0) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(0) != 0) { bad += 1; }
    if (tg_class(1) != 1) { bad += 1; }
    if (tg_class(2) != 1) { bad += 1; }
    if (tg_class(1) != 1) { bad += 1; }
    if (foo() != 4) { bad += 1; }
    if (birch_tree() != 5) { bad += 1; }
    if (apx_supported() != 6) { bad += 1; }
    if (multiple_enabled() != 17) { bad += 1; }
    if (no_apx_supported() != 7) { bad += 1; }
    if (ndd_enabled() != 9) { bad += 1; }
    if (ccmp_enabled() != 10) { bad += 1; }
    if (nf_enabled() != 11) { bad += 1; }
    if (cf_enabled() != 12) { bad += 1; }
    if (zu_enabled() != 13) { bad += 1; }
    if (push2pop2_enabled() != 14) { bad += 1; }
    if (ppx_enabled() != 15) { bad += 1; }
    if (jmpabs_enabled() != 16) { bad += 1; }
    baseline();
    v2();
    return bad;
}
