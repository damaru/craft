// source: refs/rust/src/llvm-project/clang/test/Sema/arm-branch-protection-attr-warn.c
// tags: sema aarch64
// review: ok
// c-note: upstream warns for every function whose target attribute string names
// an unsupported branch-protection for the thumbv6m target. SafeC has no target
// attributes, so the five attributes are dropped and each function keeps its
// (empty) body: f1 through f5. main is added for run mode.
fn f1() -> void {
}

fn f2() -> void {
}

fn f3() -> void {
}

fn f4() -> void {
}

fn f5() -> void {
}

fn main() -> i32 {
    f1();
    f2();
    f3();
    f4();
    f5();
    return 0;
}
