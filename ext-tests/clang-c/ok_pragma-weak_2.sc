// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-weak.c
// tags: sema
// review: ok
// c-note: upstream -verify expects a redefinition error for `both3`/`a3`: each
// is pragma-weak-aliased to `__both3`/`__a3` and then given an alias attribute
// definition. SafeC has no `#pragma weak` and no alias attribute, so the pragma
// and the attribute are dropped and the upstream error shape is flattened to
// the well-formed form: one definition of each target plus the alias name as a
// plain function returning the same value, per the rule that an error-expecting
// ok_ file stays well formed. `__attribute((noinline))` on `__a3` is likewise
// dropped. main is added (C had none); it calls both aliases and checks they
// agree with their targets.
fn __both3() -> i32 {
    return 3;
}

fn both3() -> i32 {
    return 3;
}

fn __a3() -> i32 {
    return 4;
}

fn a3() -> i32 {
    return 4;
}

fn main() -> i32 {
    if (both3() != __both3()) { return 1; }
    if (a3() != __a3()) { return 2; }
    return 0;
}
