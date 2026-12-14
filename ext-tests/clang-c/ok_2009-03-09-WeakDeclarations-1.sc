// source: refs/rust/src/llvm-project/clang/test/Sema/2009-03-09-WeakDeclarations-1.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `ext_weak_import`, `decl_weak_import`, `decl_initialized_weak_import` became const
// c-note: the test only checks warnings for misplaced `weak_import` attributes
// on darwin. SafeC has no attributes and no weak imports, so the attribute is
// dropped and each declaration is an ordinary var or fn (there is no extern
// global in SafeC, so ext_weak_import is a definition). main is added for the
// run-mode area.
const ext_weak_import: i32 = 0;

const decl_weak_import: i32 = 0;
const decl_initialized_weak_import: i32 = 13;

fn ext_f() -> i32 {
    return 0;
}

fn def_f() -> i32 {
    return 0;
}

fn decl_f() -> i32 {
    return 0;
}

fn main() -> i32 {
    return decl_initialized_weak_import - 13;
}
