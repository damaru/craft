// source: refs/rust/src/llvm-project/clang/test/Sema/block-return-2.c
// tags: sema blocks
// review: ok
// c-note: SafeC has no Clang blocks and no noreturn attribute on blocks: ^(void) __attribute__((noreturn)) { }() becomes the named empty fn blk_noret. Upstream expects an error (block declared 'noreturn' should not return); made well formed by keeping the empty body as a plain void fn (the noreturn qualifier is dropped) while keeping the shape. main added (C has none).
fn blk_noret() -> void { }
fn foo() -> i32 { blk_noret(); return 0; }
fn main() -> i32 { return foo(); }
