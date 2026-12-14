// source: refs/rust/src/llvm-project/clang/test/Parser/captured-statements.c
// tags: parser
// review: ok
// c-note: upstream is a parse-only -verify test for `#pragma clang __debug
// captured`: test1 expects a warning for extra tokens and test2 expects an
// error (expected '{') for a captured statement not followed by a block.
// SafeC has no such pragma and no captured statements, so both bodies become
// plain well-formed blocks (empty block; a block holding a declaration),
// keeping the shape. main is added for the run-mode area (upstream has no main).
fn test1() -> void {
    var x: i32 = 0;
    x = x + 1;
    {
    }
}

fn test2() -> void {
    var x: i32 = 0;
}

fn main() -> i32 {
    test1();
    test2();
    return 0;
}
