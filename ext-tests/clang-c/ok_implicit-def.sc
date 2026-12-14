// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-def.c
// tags: sema
// review: ok
// c-note: upstream (no -verify; -std=c89 accepts, -std=c99
// -pedantic-errors rejects) is a 3-line file: `int A(void) { return
// X(); }` where X is implicitly declared in C89 and an error in C99.
// SafeC has no implicit declarations, so X is declared as a stub
// function x_stub returning 0 before A; A keeps its name and return
// shape. Added main for run mode (upstream has none).
fn x_stub() -> i32 { return 0; }

fn A() -> i32 {
    return x_stub();
}

fn main() -> i32 {
    if (A() != 0) { return 1; }
    return 0;
}
