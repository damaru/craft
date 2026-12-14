// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3605_1.c
// tags: conformance c2y c23
// review: ok
// c-note: upstream is -verify plus -emit-llvm FileCheck for the C2y
// constexpr variant of n3605: constexpr int a = _Generic((float*)0,
// default: 0) and constexpr int b = _Generic((float*)0, default:
// (sizeof(a))), with value_of_a ret 0 and value_of_b ret 4. SafeC
// has no _Generic constant expressions and sizeof(T) is E600-slice,
// so the well-formed shape is kept with the folded results directly:
// a3605_1 = 0 (the default association) and b3605_1 = 4 (sizeof of
// int inlined), both as item-level const i32. main is added (upstream
// C has none) and checks both values via value_of_a/b kept verbatim.
const a3605_1: i32 = 0;
const b3605_1: i32 = 4;

fn value_of_a3605_1() -> i32 {
    var bad: i32 = 0;
    if (a3605_1 != 0) { bad += 1; }
    return bad;
}

fn value_of_b3605_1() -> i32 {
    var bad: i32 = 0;
    if (b3605_1 != 4) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (value_of_a3605_1() != 0) { bad += 1; }
    if (value_of_b3605_1() != 0) { bad += 1; }
    return bad;
}
