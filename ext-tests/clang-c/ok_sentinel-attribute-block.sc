// source: refs/rust/src/llvm-project/clang/test/Sema/sentinel-attribute-block.c
// tags: sema
// review: ok
// c-note: upstream only checks that a sentinel attribute on a block variable
// does not crash clang, with a warning that sentinel requires named
// arguments. SafeC has no blocks and no sentinel attribute, so the block
// variable becomes a function-pointer var of one i32 argument holding a
// plain stub fn, called in foo and checked in main. main is added for the
// run-mode area.
fn sentinel_block(a: i32) -> i32 {
    return a + 1;
}

fn foo() -> i32 {
    var blk: (i32) -> i32 = sentinel_block;
    return blk(0);
}

fn main() -> i32 {
    if (foo() != 1) { return 1; }
    return 0;
}
