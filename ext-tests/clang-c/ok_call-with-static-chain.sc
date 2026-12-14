// source: refs/rust/src/llvm-project/clang/test/Sema/call-with-static-chain.c
// tags: sema blocks
// review: ok
// c-note: upstream (-verify, -fblocks) keeps one well-formed call
// `__builtin_call_with_static_chain(f(), f)` in g and marks the other
// forms expected-errors (bare f, block call, builtin call as first arg;
// non-pointer 42 as second arg). SafeC has no
// __builtin_call_with_static_chain and no blocks, and a pointer argument
// does not lower, so the stub folds to the representative shape: g calls
// f() once and the static-chain argument and all expected-error forms
// are dropped. Main added for run mode (no C main).
fn f() -> void {
}

fn g() -> void {
    f();
}

fn main() -> i32 {
    g();
    return 0;
}
