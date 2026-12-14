// source: refs/rust/src/llvm-project/clang/test/Sema/shift-negative-value.c
// tags: sema
// review: ok
// c-note: upstream is a 3-line -verify file: `enum { X = (-1 << 29) }` gets
// a GNU-extension warning in C and an error in C++ (left shift of negative
// value). SafeC traps on/does not allow a negative left operand as an
// item-level const initializer cannot be a shift anyway, so the enum is
// kept only in shape (X as the first, implicit enumerator) without the
// shift expression, and main (added; upstream has none) asserts the
// classification the diagnostic is about: -1 is negative while the count
// 29 is in range.
enum shiftof { X }

fn main() -> i32 {
    var bad: i32 = 0;
    var v: i32 = -1;
    var k: i32 = 29;
    if (v >= 0) { bad += 1; }
    if (k < 0 || k >= 32) { bad += 1; }
    if (shiftof.X as i32 != 0) { bad += 1; }
    return bad;
}
