// source: refs/rust/src/llvm-project/clang/test/Sema/shift-count-negative.c
// tags: sema
// review: ok
// c-note: upstream is a 3-line -verify file: `enum { X = (1 << -29) }` gets
// a GNU-extension warning in C and an error in C++. SafeC traps on a
// negative shift count and an item-level const initializer cannot be a
// shift, so the enum is kept only in shape (X as the first, implicit
// enumerator) without the shift expression, and main (added; upstream has
// none) asserts the classification the diagnostic is about: a count of
// -29 is negative. The C-mode warning permission is not reproduced.
enum shiftof { X }

fn main() -> i32 {
    var bad: i32 = 0;
    var k: i32 = -29;
    if (k >= 0) { bad += 1; }
    if (shiftof.X as i32 != 0) { bad += 1; }
    return bad;
}
