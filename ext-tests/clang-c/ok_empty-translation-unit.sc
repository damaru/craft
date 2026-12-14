// source: refs/rust/src/llvm-project/clang/test/Parser/empty-translation-unit.c
// tags: parser c99
// review: ok
// c-note: upstream is an empty translation unit (only an #include of an empty
// header and one #define) that clang accepts with just the pedantic warning
// that a TU needs a declaration. SafeC cannot emit a buildable program from
// an empty file, so the #define becomes a const, the empty include is dropped,
// and main is added returning 0 when the macro value is the C value 1. Empty
// {} braces for the missing declaration are not expressible; the const is the
// sole declaration, keeping the shape "one macro, no functions in C".
const A_MACRO_IS_NOT_GOOD_ENOUGH: i32 = 1;

fn main() -> i32 {
    if (A_MACRO_IS_NOT_GOOD_ENOUGH != 1) { return 1; }
    return 0;
}
