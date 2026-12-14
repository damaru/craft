// source: refs/rust/src/llvm-project/clang/test/Sema/block-return-1.c
// tags: sema blocks
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var global `j` kept mutable
// c-note: SafeC has no Clang blocks: the block literal ^(void){ if (j) return 1; }() becomes the named fn blk_j, with j passed in (a plain fn does not capture). Upstream expects an error (non-void block does not return a value in all control paths); made well formed by adding return 0; on the fall-through path while keeping the shape. main added (C has none). Asserts blk_j(0)==0 and blk_j(1)==1.
var j: i32 = 0;
fn blk_j(jv: i32) -> i32 {
    if (jv != 0) { return 1; }
    return 0;
}
fn foo() -> i32 { unsafe { return blk_j(j); } }
fn main() -> i32 {
    if (foo() != 0) { return 1; }
    unsafe { j = 1; }
    if (foo() != 1) { return 2; }
    return 0;
}
