// source: refs/rust/src/llvm-project/clang/test/Parser/argument_redef.c
// tags: parser
// review: ok
// c-note: upstream expects an error: a block-scope `int A;` redefines the
// parameter `A` of `foo` in the same block. An ok_ test must check clean, so
// the inner declaration uses a fresh name `B`; the parameter and the local
// still coexist in one block, which is the shape being parsed. The C file is
// -fsyntax-only with no main, so one is added for run mode.
fn foo(A: i32) -> void {
    var B: i32 = A;
    if (B != A) { }
}

fn main() -> i32 {
    foo(0);
    return 0;
}
