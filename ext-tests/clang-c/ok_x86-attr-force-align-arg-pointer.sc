// source: refs/rust/src/llvm-project/clang/test/Sema/x86-attr-force-align-arg-pointer.c
// tags: sema x86
// review: fixed `a` migrated from `var` to `const` and the fn-pointer global call wrapped in a statement-form `unsafe` block (ISS-173/E401; const fn-pointer is E511)
// c-note: upstream warns when force_align_arg_pointer is put on a variable
// and is silent on function declarations/definitions and on function-pointer
// typedefs. SafeC has no attributes, so the attribute is dropped everywhere:
// `a` becomes an ordinary read-only global (const, since it is never
// assigned), b/c/d become definitions (SafeC has no
// separate declaration form to repeat the attribute on), and the function
// pointer variable plus the p2/e typedefs all become the one () -> void
// function type. The function-pointer global `p` must stay `var` (a
// `const` fn pointer is E511), so its call is a statement-form `unsafe`
// block. main is added (the C test has none).
type fp = () -> void;

type p2 = fp;

type e = fp;

const a: i32 = 0;

var p: fp = b;

fn b() -> void {
}

fn c() -> void {
}

fn d() -> void {
}

fn main() -> i32 {
    b();
    c();
    d();
    unsafe { p(); }
    return a;
}
