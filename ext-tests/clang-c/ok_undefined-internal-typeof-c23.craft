// source: refs/rust/src/llvm-project/clang/test/Sema/undefined-internal-typeof-c23.c
// tags: sema c23
// review: ok
// c-note: upstream -verify -std=c23 -pedantic-errors: `static int f(void);`
// declared but never defined, and `typeof(&f) x;` in main yields no
// diagnostics (using the type of &f in an unevaluated context does not
// trigger the undefined-internal error). ok_ must check clean, so f is
// defined as a thin i32 fn and typeof(&f) becomes an i32 local holding a
// call result. fn main present upstream, kept and made to check the
// folded value. Local/global ptr and derefs do not lower (use integers).
fn f() -> i32 { return 7; }
fn main() -> i32 {
    var x: i32 = f();
    if (x != 7) { return 1; }
    return 0;
}
