// source: refs/rust/src/llvm-project/clang/test/Parser/c23-constexpr.c
// tags: parser c23
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream is -verify in both c23 and c17 modes. SafeC has no
// `constexpr` specifier and no `_Atomic`, so the error/warning cases are
// made well formed keeping the shape: `constexpr int a = 0` and
// `_Atomic constexpr int b = 0` (c23-error "constexpr variable cannot have
// type const _Atomic(int)") become plain const i32 items a and b;
// `void func(int array[constexpr])` (c23-error "expected expression" in the
// array bound) becomes func taking an i32; `int static constexpr c = 1`
// (c17-error) becomes a plain global c. Item-level const with a shift
// initializer is E601-adjacent, so literal values only. main is added (C
// test has none) and checks the values.
const a: i32 = 0;
const b: i32 = 0;
const c: i32 = 1;

fn func(array: i32) -> i32 {
    return array;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (a != 0) { bad += 1; }
    if (b != 0) { bad += 1; }
    if (c != 1) { bad += 1; }
    if (func(3) != 3) { bad += 1; }
    return bad;
}
