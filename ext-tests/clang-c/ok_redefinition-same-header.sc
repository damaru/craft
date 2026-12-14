// source: refs/rust/src/llvm-project/clang/test/Sema/redefinition-same-header.c
// tags: sema
// review: fixed E401/ISS-173 migration: read-only global yyy became const
// c-note: upstream writes `int yyy = 42;` into an unguarded a.h, includes it
// twice, and expects a redefinition error for yyy plus notes about the
// unguarded header and the two include sites. SafeC is one file with no
// #include of a generated header and no include guards to omit, and an ok_
// file must check and run, so the twice-included header collapses to its
// single definition: var yyy = 42 (the second inclusion, which redefinition
// would error on, is dropped; the error itself is not reproduced). fn
// foo() keeps reading yyy; fn main added (C has none) returning 0.
const yyy: i32 = 42;

fn foo() -> i32 {
    return yyy;
}

fn main() -> i32 {
    var n: i32 = foo();
    if (n != 42) {
        return 1;
    }
    return 0;
}
