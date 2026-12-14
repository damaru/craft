// source: refs/rust/src/llvm-project/clang/test/Sema/diagnose_if.c
// tags: sema
// review: ok
// c-note: upstream -verify matrix for __attribute__((diagnose_if(...))):
// failures 1-9 (arg count / non-string / invalid diagnostic type /
// undeclared ident), never_constant (non-constant expr, globalVar),
// alwaysok/neverok/alwayswarn/neverwarn (constant 0/1, error vs warning,
// function-pointer uses), abs (arg-dependent q>=0), ovl1/ovl2 overloadable
// (char*/void* overloads, ambiguous), errorWarnDiagnose{,Arg}1-3 (stacked
// error+warning attrs, error wins), warnWarn (two warnings), declsStack
// Err/Warn1-3 (redeclarations stacking attrs before/after use),
// noMsg (empty message), alwaysWarnWithArg (1||a), system-header include,
// underbarName (__diagnose_if__ spelling), constCharStar/charStar
// (!str[0] empty-string test). SafeC has no diagnose_if attribute, no
// overloading and no __attribute__; str params become i32 descriptors:
// pointer params use the ptr gap (local/global ptr, most derefs and null to
// a ptr param do not lower, use integers), so const char*/char*/void* all
// become i32 (0 = null/empty, nonzero = non-null/non-empty) and str has no
// == or length. Each diagnose_if predicate+kind is folded to its 0/1 (or
// i32 0/1 for bool locals, which do not lower) verdict helper and main
// checks every ok_ call shape from upstream: constant folds, arg-dependent
// abs/ovl/errorWarn/declsStack predicates, stacked-attr precedence (first
// error wins, warning+warning both fire counted as 2), and empty-string
// (!str[0]) cases. Function-pointer uses are dropped (ptr gap). Redundant
// malformed-attr failures 1-9 and never_constant have no well-formed shape
// to keep beyond the predicate helpers. #include of system header dropped.
fn alwaysok(q: i32) -> i32 { return 0; }
fn neverok(q: i32) -> i32 { return 1; }
fn alwayswarn(q: i32) -> i32 { return 1; }
fn neverwarn(q: i32) -> i32 { return 0; }
fn abs(q: i32) -> i32 {
    if (q >= 0) { return 1; }
    return 0;
}
fn ovl1(n: i32) -> i32 {
    if (n != 0) { return 1; }
    return 0;
}
fn ovl2(n: i32) -> i32 {
    if (n != 0) { return 1; }
    return 0;
}
fn errorWarnDiagnose1() -> i32 { return 1; }
fn errorWarnDiagnose2() -> i32 { return 1; }
fn errorWarnDiagnose3() -> i32 { return 1; }
fn errorWarnDiagnoseArg1(a: i32) -> i32 {
    if (a == 1) { return 1; }
    return 0;
}
fn errorWarnDiagnoseArg2(a: i32) -> i32 {
    if (a == 1) { return 1; }
    return 0;
}
fn errorWarnDiagnoseArg3(a: i32) -> i32 {
    if (a == 1) { return 1; }
    return 0;
}
fn warnWarnDiagnose() -> i32 { return 2; }
fn declsStackErr1(a: i32) -> i32 {
    if ((a & 1) != 0) { return 1; }
    if ((a & 2) != 0) { return 2; }
    return 0;
}
fn declsStackErr2() -> i32 { return 1; }
fn declsStackErr3() -> i32 { return 1; }
fn declsStackWarn1(a: i32) -> i32 {
    var n: i32 = 0;
    if ((a & 1) != 0) { n += 1; }
    if ((a & 2) != 0) { n += 1; }
    return n;
}
fn declsStackWarn2() -> i32 { return 1; }
fn declsStackWarn3() -> i32 { return 1; }
fn noMsg(n: i32) -> i32 {
    if (n != 0) { return 1; }
    return 0;
}
fn alwaysWarnWithArg(a: i32) -> i32 { return 1; }
fn underbarName(a: i32) -> i32 {
    if (a != 0) { return 1; }
    return 0;
}
fn constCharStar(s: i32) -> i32 {
    if (s == 0) { return 1; }
    return 0;
}
fn charStar(s: i32) -> i32 {
    if (s == 0) { return 1; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var m: i32 = -1;
    if (alwaysok(0) != 0) { bad += 1; }
    if (alwaysok(1) != 0) { bad += 1; }
    if (alwaysok(m) != 0) { bad += 1; }
    if (neverok(0) != 1) { bad += 1; }
    if (neverok(1) != 1) { bad += 1; }
    if (neverok(m) != 1) { bad += 1; }
    if (alwayswarn(m) != 1) { bad += 1; }
    if (neverwarn(1) != 0) { bad += 1; }
    if (abs(-1) != 0) { bad += 1; }
    if (abs(1) != 1) { bad += 1; }
    if (abs(m) != 0) { bad += 1; }
    if (ovl1(0) != 0) { bad += 1; }
    if (ovl1(1) != 1) { bad += 1; }
    if (ovl2(1) != 1) { bad += 1; }
    if (errorWarnDiagnose1() != 1) { bad += 1; }
    if (errorWarnDiagnose2() != 1) { bad += 1; }
    if (errorWarnDiagnose3() != 1) { bad += 1; }
    if (errorWarnDiagnoseArg1(1) != 1) { bad += 1; }
    if (errorWarnDiagnoseArg1(0) != 0) { bad += 1; }
    if (errorWarnDiagnoseArg2(1) != 1) { bad += 1; }
    if (errorWarnDiagnoseArg3(1) != 1) { bad += 1; }
    if (warnWarnDiagnose() != 2) { bad += 1; }
    if (declsStackErr1(0) != 0) { bad += 1; }
    if (declsStackErr1(1) != 1) { bad += 1; }
    if (declsStackErr1(2) != 2) { bad += 1; }
    if (declsStackErr1(3) != 1) { bad += 1; }
    if (declsStackErr2() != 1) { bad += 1; }
    if (declsStackErr3() != 1) { bad += 1; }
    if (declsStackWarn1(0) != 0) { bad += 1; }
    if (declsStackWarn1(1) != 1) { bad += 1; }
    if (declsStackWarn1(2) != 1) { bad += 1; }
    if (declsStackWarn1(3) != 2) { bad += 1; }
    if (declsStackWarn2() != 1) { bad += 1; }
    if (declsStackWarn3() != 1) { bad += 1; }
    if (noMsg(1) != 1) { bad += 1; }
    if (noMsg(0) != 0) { bad += 1; }
    if (alwaysWarnWithArg(m) != 1) { bad += 1; }
    if (underbarName(1) != 1) { bad += 1; }
    if (constCharStar(1) != 0) { bad += 1; }
    if (charStar(1) != 0) { bad += 1; }
    if (constCharStar(0) != 1) { bad += 1; }
    if (charStar(0) != 1) { bad += 1; }
    return bad;
}
