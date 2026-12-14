// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nonblocking-sema.c
// tags: sema
// review: ok
// c-note: upstream expects two errors ("'nonblocking' function must have a
// prototype") on the unprototyped definitions of noproto and f1. SafeC has no
// function-effect attributes and every function decl here has a body, so both
// errors are dropped: the shapes stay as plain functions, noproto(void) keeps
// its `blocking` attribute's function, and f1 keeps the declaration-shape
// (prototype-like empty-parameter fn) followed by its definition-shape call.
// `main` added for run mode (the C file is syntax-only, no main).
fn noproto() -> i32 {
    return 0;
}

fn noproto_void() -> i32 {
    return 1;
}

fn f1() -> i32 {
    return 2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (noproto() != 0) { bad += 1; }
    if (noproto_void() != 1) { bad += 1; }
    if (f1() != 2) { bad += 1; }
    return bad;
}
