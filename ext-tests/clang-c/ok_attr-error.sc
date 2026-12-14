// source: refs/rust/src/llvm-project/clang/test/Sema/attr-error.c
// tags: sema
// review: ok
// c-note: upstream expects errors for error/warning attribute misuse
// (no arg, non-string arg, on a parameter/statement, error+warning
// together, redeclaration order). SafeC has no such attributes, so every
// declaration becomes a plain fn with its C signature (`bad1` parameter
// attribute dropped, statement attribute in bad2 dropped); calls are not
// added -- calling an error-attribute fn upstream is an error, and the
// declarations alone preserve the test shape. Added main returning 0
// (upstream is -fsyntax-only, no main).
fn good0() -> i32 {
    return 0;
}

fn bad0() -> i32 {
    return 0;
}

fn bad1(param: i32) -> i32 {
    return param;
}

fn bad2() -> i32 {
    var dummy: i32 = 0;
    if (dummy != 0) { return 1; }
    return 0;
}

fn bad3() -> i32 {
    return 0;
}

fn good1() -> i32 {
    return 0;
}

fn bad4() -> i32 {
    return 0;
}

fn bad5() -> i32 {
    return 0;
}

fn foo() -> void {
}

fn main() -> i32 {
    if (bad1(3) != 3) { return 1; }
    if (bad2() != 0) { return 2; }
    return 0;
}
