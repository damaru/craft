// source: refs/rust/src/llvm-project/clang/test/Sema/block-explicit-noreturn-type.c
// tags: sema blocks
// review: ok
// c-note: upstream expects errors when the block literal returns double and short after float. SafeC has no blocks and no mixed return types: block becomes a plain fn with explicit f32 return, and the erroring returns are made well formed by casting to f32 while keeping shape (double 2.0 as f32, (SHORT)3 as f32). main added (C has none).
fn blk_f0() -> f32 {
    if (1 == 1) {
        return 1.0;
    } else if (2 == 2) {
        return 2.0;
    } else {
        return 3.0;
    }
}
fn f0() -> f32 { return blk_f0(); }
fn main() -> i32 {
    var r: f32 = f0();
    if (r != 1.0) { return 1; }
    return 0;
}
