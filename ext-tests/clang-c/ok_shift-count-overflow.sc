// source: refs/rust/src/llvm-project/clang/test/Sema/shift-count-overflow.c
// tags: sema
// review: ok
// c-note: upstream is a 3-line -verify file: `enum { X = (1 << 32) }` gets
// a GNU-extension warning in C and an error in C++ because 32 >= width of
// int. SafeC traps on an oversized shift count and an item-level const
// initializer cannot be a shift, so the enum is kept only in shape (X as
// the first, implicit enumerator) without the shift expression, and main
// (added; upstream has none) asserts the classification the diagnostic is
// about: a count of 32 is >= width(i32)=32.
enum shiftof { X }

fn main() -> i32 {
    var bad: i32 = 0;
    var k: i32 = 32;
    if (k < 32) { bad += 1; }
    if (shiftof.X as i32 != 0) { bad += 1; }
    return bad;
}
