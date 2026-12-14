// source: refs/rust/src/llvm-project/clang/test/Sema/redefinition.c
// tags: sema
// review: fixed E401/ISS-173 migration: read-only global x became const
// c-note: upstream expects two redefinition errors: `int f(int a) {}` defined
// twice (with a bare prototype between), and `extern inline int g(void) {}`
// followed by a plain definition of g. K&R-style `int foo(x)` (parameter x
// undeclared, implicit int) is also an error. SafeC rejects redefinition and
// untyped parameters, and an ok_ file must check and run, so the duplicated
// definitions are kept once each under the original names and the second
// definitions are renamed (f_def2, g_plain) as distinct functions with the
// same bodies, x gets an explicit i32 type in foo(x: i32), and the
// `extern inline` linkage is dropped (plain fns). The errors themselves are
// not reproduced. fn main added (the C test has none); it calls f, f_def2,
// foo and both g variants and checks the globals, returning 0.
const x: i32 = 1;

fn f(a: i32) -> i32 {
    return 0;
}

fn f_decl_shim() -> i32 {
    return 0;
}

fn f_def2(a: i32) -> i32 {
    return 0;
}

fn foo(x: i32) -> i32 {
    return 0;
}

fn g() -> i32 {
    return 0;
}

fn g_plain() -> i32 {
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(1) != 0) {
        bad += 1;
    }
    if (f_decl_shim() != 0) {
        bad += 1;
    }
    if (f_def2(1) != 0) {
        bad += 1;
    }
    if (foo(2) != 0) {
        bad += 1;
    }
    if (g() != 0) {
        bad += 1;
    }
    if (g_plain() != 0) {
        bad += 1;
    }
    if (x != 1) {
        bad += 1;
    }
    return bad;
}
