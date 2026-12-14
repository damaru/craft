// source: refs/rust/src/llvm-project/clang/test/Sema/err-decl-block-extern-no-init.c
// tags: sema
// review: fixed x and y are only read, so they became const items (E401)
// c-note: expected-error upstream (2x: block-scope extern with an
// initializer, for x and for y). SafeC has no block-scope extern, so the
// well-formed shape is kept: file-scope x and y, and foo/bar read them
// instead of redeclaring them with an initializer (the initializer is
// dropped, as the C error forbids it). main added for run mode; the C
// test has none.  x and y are only ever read, so they are `const` items.
const x: i32 = 0;
const y: i32 = 0;

fn foo() -> i32 {
    return x;
}

fn bar() -> i32 {
    return y;
}

fn main() -> i32 {
    if (foo() != 0) { return 1; }
    if (bar() != 0) { return 2; }
    return 0;
}
