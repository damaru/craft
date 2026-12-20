// source: refs/rust/src/llvm-project/clang/test/Parser/block-pointer-decl.c
// tags: parser blocks
// review: fixed my_block returns captured_argc (1, the value at literal creation) * inval
// c-note: expected-no-diagnostics upstream. SafeC has no Clang blocks, so the
// block types are lowered by hand to function-pointer types: `int (^a)(float,
// int)` is `(f32, i32) -> i32`, the block literal `^(int inval) { ... }` is the
// named fn my_block, and `blockTaker(blockptr, 6)` stays the same call through
// the fn pointer. The captured argc is passed as a named
// constant instead of being captured (a plain fn pointer does not capture), and
// the printf prints only inval.
use io = cinclude("stdio.h");

struct blockStruct {
    a: (f32, i32) -> i32,
    b: i32,
}

fn my_block(inval: i32) -> i32 { unsafe {
    io.printf("Inputs: %d.\n", inval);
    // The block captures argc when it is created, where argc is still 1.
    const captured_argc: i32 = 1;
    return captured_argc * inval;
} }

fn blockTaker(myBlock: (i32) -> i32, other_input: i32) -> i32 {
    return 5 * myBlock(other_input);
}

fn main() -> i32 { unsafe {
    var argc: i32 = 1;
    var blockptr: (i32) -> i32 = my_block;
    argc = 10;
    io.printf("I got: %d.\n", blockTaker(blockptr, 6));
    return 0;
} }
