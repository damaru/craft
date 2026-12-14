// source: refs/rust/src/llvm-project/clang/test/Sema/warn-missing-variable-declarations.c
// tags: sema
// review: fixed the five item globals to read-only const (E401)
// c-note: upstream is -verify -Wmissing-variable-declarations:
// a non-static file-scope variable definition with no PRIOR extern
// declaration warns "no previous extern declaration for non-static
// variable 'X'" (plus a 'declare static' note; on the tentative
// `int vbad2;` line the warning lands only on the later `= 10`
// definition). vbad1 (bare def), vbad2 (tentative then definition),
// vbad3 (anonymous-struct variable) and vbad4 (definition BEFORE
// its later extern - too late) warn; vgood1 (extern first, then
// tentative, then definition) is silent. SafeC has no extern/
// tentative declarations and a file-scope aggregate initializer
// warns "initializer element is not constant", so each variable is
// a real read-only item-level i32 const (vbad3's anonymous struct is a named
// Anon used as a local in check_all, its global is the i32 lane),
// and warns(prior_extern) encodes the rule: 1 iff prior_extern==0.
// Sequence mirrors upstream order: vbad1..vbad4 with prior=0
// (vbad4's later extern does not rescue it), vgood1 with prior=1;
// total warned = 4. main is added (upstream has none).
struct Anon { mgood1: i32 }
const vbad1: i32 = 0;
const vbad2: i32 = 10;
const vbad3: i32 = 0;
const vbad4: i32 = 10;
const vgood1: i32 = 10;
fn warns(prior_extern: i32) -> i32 {
    if (prior_extern == 1) { return 0; }
    return 1;
}
fn check_all() -> i32 {
    var bad: i32 = 0;
    var n: i32 = 0;
    var anon: Anon = Anon { mgood1: 0 };
    if (anon.mgood1 != 0) { bad += 1; }
    n += warns(0);
    n += warns(0);
    n += warns(0);
    n += warns(0);
    n += warns(1);
    if (n != 4) { bad += 1; }
    if (vbad1 != 0) { bad += 1; }
    if (vbad2 != 10) { bad += 1; }
    if (vbad3 != 0) { bad += 1; }
    if (vbad4 != 10) { bad += 1; }
    if (vgood1 != 10) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    return check_all();
}
