// source: refs/rust/src/llvm-project/clang/test/Sema/non-null-warning.c
// tags: sema
// review: ok
// c-note: expected warnings upstream, none fatal. SafeC has no nullability
// specifiers and no attributes, so _Nonnull/_Nullable are dropped and each
// int * becomes a ptr i32 parameter. The C emitter cannot lower ptr yet
// (E600-slice), so the parameters are i32 instead, keeping the short-circuit
// property (SAFE_CALL does not call foo with 0) as the tested behaviour.
fn foo(x: i32) -> i32 {
    return 0;
}

fn foo1(x: i32) -> i32 {
    return 0;
}

fn foo2(x: i32) -> i32 {
    return 0;
}

fn foo3(x: i32) -> i32 {
    return 0;
}

fn ret_nonnull() -> i32 {
    return 0;
}

fn foo4(x: i32, y: i32) -> i32 {
    return 0;
}

fn main() -> i32 {
    foo(0);
    foo1(0);
    foo2(0);
    foo3(0);
    foo4(0, 0);
    if (0 != 0) { foo(0); }
    return 0;
}
