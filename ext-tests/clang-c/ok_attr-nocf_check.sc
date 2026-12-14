// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nocf_check.c
// tags: sema
// review: ok
// c-note: upstream expects a conflicting-types error for the
// nocf_check/plain redeclaration, warnings for nocf_check on a variable
// and a parameter, an incompatible-function-pointer error for the
// attributed/non-attributed assignment, and an error for nocf_check(1).
// SafeC has no attributes and function-pointer types have no attribute
// qualifiers to conflict, so explicitly attributed pointers do not lower
// as distinct types: both FuncPointerWithNoCfCheck and FuncPointer become
// the same alias `() -> void`, and the mismatch assignment/call in the C
// file becomes a plain field-free use (a plain alias assignment is
// well-typed here, so no error can be produced). The remaining error
// shapes are kept as plain fns/vars: testNoCfCheck/testNoCfCheckImpl keep
// their signatures, the nocf_check variable i becomes a global var (the
// parameter case keeps its f64 parameter), and testNoCfCheckParams keeps
// its i32 return. Added main returning 0 (upstream is -fsyntax-only,
// no main).
type FuncPointerWithNoCfCheck = () -> void;
type FuncPointer = () -> void;

var i: i32 = 0;

fn testNoCfCheck() -> void {
}

fn testNoCfCheckImpl(d: f64) -> void {
    if (d != 0.0) { }
}

fn testNoCfCheckMismatch(f: FuncPointer) -> void {
    var fNoCfCheck: FuncPointerWithNoCfCheck = f;
    fNoCfCheck();
}

fn testNoCfCheckParams() -> i32 {
    return 0;
}

fn main() -> i32 {
    testNoCfCheck();
    testNoCfCheckImpl(0.0);
    if (testNoCfCheckParams() != 0) { return 1; }
    return 0;
}
