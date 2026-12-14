// source: refs/rust/src/llvm-project/clang/test/Sema/block-return-3.c
// tags: sema blocks
// review: ok
// c-note: SafeC has no Clang blocks: ^int(void){ }() becomes the named fn blk_i. Upstream expects an error (non-void block does not return a value); made well formed by adding return 0; while keeping the shape. main added (C has none).
fn blk_i() -> i32 { return 0; }
fn foo() -> i32 { return blk_i(); }
fn main() -> i32 { return foo(); }
